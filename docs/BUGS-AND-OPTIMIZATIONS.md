# BruceEvolution v0.1 Hata Düzeltmeleri ve Optimizasyon Kaydı

Bu belge, stok **Bruce v1.17** tabanından **BruceEvolution v0.1** sürümüne geçerken M5StickS3 (`ESP32-S3-PICO-1-N8R8`) üzerinde tespit edilen ve kök nedenleriyle çözülen tüm donanım, bellek, kilitlenme ve kullanıcı arayüzü hatalarını kayıt altına alır.

### English summary

- 24 root-cause fixes on top of Bruce 1.17: menu `Esc` traps, iBeacon/BLE host overflow, base-MAC overwrite, BLE API teardown and battery-task use-after-free, Ninebot exit, EVIL portal/WiFi actions, pin editors, IR/deep-sleep, LittleFS recovery and DRAM savings.
- Final validation: 48/48 menu paths open and exit, coredump region `0x7F0000` is empty.
- Measured builds: full `4,727,840 B` (`f8a311ec…`), lite `2,846,720 B` (`4d9a06d8…`); hashes are repeated in `SHA256SUMS.txt` on the release.
- Each section documents the symptom, root cause, fix and on-device verification; section 3.1 is the full sweep and section 4 the final build table.

---

## 1. Upstream `dev` Dalından Alınan Temel Düzeltmeler

Bruce v1.17 etiketinin ilerisinde bulunan ve StickS3 kararlılığını doğrudan etkileyen üç upstream düzeltmesi korunarak entegre edildi:
- **PR #3082:** SD kart okuma hatasında SPI yeniden bağlama (remount) düzeltmesi, MISO hattını serbest bırakmak için trailing `0xFF` saat darbesi ve `USBSerial::vprintf` biçimlendirme yaması.
- **PR #3092:** `sdWait` için iki ardışık `0xFF` doğrulaması ve `sdWriteSector` meşgul (busy) beklemesi; paylaşımlı SPI hattında SD kart düşmelerini azaltır.
- **PR #3139:** İki katmanlı DMA koruma kapısı (`src/core/radio_mem.h`: `radioHasMemForBle()`, `radioSafeBleInit()`, `stopBLEStack()`), güvenli BLE başlatma ve Wi-Fi/BLE eşzamanlı bellek yönetimi (`BRUCE_NO_SDR_JAMMER` uyumlu).

---

## 2. P0: Anlık Çökme, Panik, Donanım Çakışması ve Açılış Kilitlenmeleri

1. **`sys_i2c` / `Wire1` Çift Sürücü Çakışması ve ES8311 Kapatma Hatası (`boards/m5stack-sticks3/interface.cpp`):**
   - *Kök neden:* `M5.begin()` GPIO `47/48` dahili I2C hattını `M5.In_I2C` ile sahiplendikten sonra `interface.cpp` tekrar `Wire1.begin(47, 48)` çağırıyor ve `M5SysWireAdapter` kilidini (`lockSysI2CBus()`) atlıyordu. Üstelik `speaker_off_timer_cb` FreeRTOS `Tmr Svc` görevinden kilitsiz çalışıyor, `disabled_bulk_data[] = {0}` dizisinin ilk baytı `0` olduğu için ES8311 hiç kapanmıyordu. `isCharging()` fonksiyonu da pil modunda her durum çiziminde `M5.Power.setExtOutput(true)` tetikliyordu.
   - *Çözüm:* `Wire1.begin(47, 48)` kaldırıldı, `setSysI2CBus(M5.In_I2C.getPort() == I2C_NUM_1 ? &Wire1 : &Wire)` kullanıldı; tüm `M5.Power.*`, `M5.In_I2C.*` ve ES8311 yazımları `lockSysI2CBus()` / `unlockSysI2CBus()` altına alındı; `disabled_bulk_data` (`0x0D=0xFC, 0x0E=0x6A, 0x00=0x00`) düzeltildi ve `isCharging()` içinde bataryada gereksiz `ExtOutput(true)` açma davranışı kaldırıldı.

2. **Deep Sleep Kalıcı Kilitlenme (`boards/m5stack-sticks3/m5stack-sticks3.ini`, `src/core/mykeyboard.cpp`):**
   - *Kök neden:* `.ini` dosyasında `-DDEEPSLEEP_WAKEUP_PIN=39` tanımlıydı. `GPIO 39` StickS3'te `TFT_MOSI` hattıdır ve ESP32-S3 RTC GPIO aralığında (`0..21`) değildir. `esp_sleep_enable_ext0_wakeup(39, LOW)` hata döndürüyor, ardından `esp_deep_sleep_start()` uyandırma kaynağı olmadan cihazı kilitliyordu.
   - *Çözüm:* `-DDEEPSLEEP_WAKEUP_PIN=11` (`SEL_BTN`, geçerli RTC GPIO) olarak değiştirildi; `goToDeepSleep()` içinde `esp_sleep_enable_ext0_wakeup` / `ext1_wakeup` sonucu `ESP_OK` değilse uykuya geçmek yerine hata mesajı gösterilip iptal edildi.

3. **StickS3 IR 5V Boost Eksikliği (`boards/m5stack-sticks3/m5stack-sticks3.ini`, `src/core/menu_items/IRMenu.cpp`):**
   - *Kök neden:* `IRMenu.cpp` 5V IR beslemesini `#if defined(ARDUINO_M5STICK_S3)` şartına bağlıyordu, ancak StickS3 `.ini` dosyasında bu makro hiç tanımlı değildi.
   - *Çözüm:* `-DARDUINO_M5STICK_S3=1` eklendi ve `IRMenu.cpp` içindeki `M5.Power.setExtOutput` çağrıları `sys_i2c` kilidiyle korundu.

4. **IR RX `G42` Sahte Sinyal Tufanı ve ISR Sızıntısı (`#2730` / `#2960`, `src/modules/ir/ir_read.cpp`):**
   - *Kök neden:* StickS3 IR alıcısı açık-kollektör (active-LOW) yapıda olmasına rağmen `INPUT_PULLUP` kaldırılmıştı ve güç açılışında `200–500 ms` süren düşük voltaj geçişi ISR'ı sahte darbelerle boğuyordu. Ayrıca `IrRead` çıkışında `irrecv.disableIRIn()` çağrılmıyordu.
   - *Çözüm:* `BRUCE_EVOLUTION` altında `INPUT_PULLUP` etkinleştirildi, ISR açılmadan önce en fazla `350 ms` boyunca (`EscPress` kontrolü ile) hattın kesintisiz `>=30 ms HIGH` kalmasını bekleyen settle koruması eklendi ve çıkışta `irrecv.disableIRIn()` çağrıldı.

5. **LittleFS Dolu İken Açılış Kilidi (`#2848` / `#2298`, `src/core/sd_functions.cpp`, `src/main.cpp`):**
   - *Kök neden:* Dahili LittleFS `<4096 B` kaldığında `displayError(..., true)` sonsuz tuş beklemesine giriyor, `taskInputHandler` ve USB Serial CLI henüz başlamadığı için cihaz kurtarılamıyordu.
   - *Çözüm:* Erken açılışta `inputTaskReady` bayrağı ve erken Seri CLI kurtarma yolu güvenceye alındı; kullanıcı kilitlenmeden USB Seri üzerinden dosya silebiliyor.

6. **USB-OTG `USB.~ESPUSB()` Tanımsız Davranışı (`src/core/massStorage.cpp`, `src/modules/others/clicker.cpp`, `src/modules/bjs_interpreter/badusb_js.cpp`):**
   - *Kök neden:* Yıkıcılar global `USB` nesnesinde açıkça `USB.~ESPUSB(); USB.enableDFU();` çağırarak use-after-destruction paniğine yol açıyor ve `ARDUINO_USB_MODE=1` üzerinde USB-CDC/JTAG bağlantısını koparıyordu. `massStorage.cpp` ayrıca yığın üzerinde kontrolsüz `blkBuffer[secSize]` VLA kullanıyordu.
   - *Çözüm:* `USB.~ESPUSB()` / `enableDFU()` çağrıları kaldırıldı; `secSize == 0` koruması ve heap tabanlı güvenli sektör tamponu eklendi.

7. **FreeRTOS Task `abort()` Paniği ve Eşzamanlı TFT Yarışı (`src/core/wifi/wifi_common.cpp`):**
   - *Kök neden:* `wifiConnectTask` erken dönüşte `vTaskDelete(NULL)` çağırmadan `return` ediyordu (FreeRTOS görevi `return` edince `abort()` paniğine girer) ve arka plan görevinden doğrudan `drawStatusBar()` çağırarak `loopTask` SPI TFT yazımlarıyla yarışıyordu.
   - *Çözüm:* Erken dönüşe `vTaskDelete(NULL)` eklendi; durum çubuğu güncellemesi `pendingStatusBarRedraw` bayrağı ile ana döngüye devredildi.

8. **WebUI `stopWebUi()` NULL Paniği ve `tftLogger` Use-After-Free (`src/core/wifi/webInterface.cpp`, `src/core/tftLogger/tftLogger.cpp`):**
   - *Kök neden:* `stopWebUi()` NULL kontrolü yapmadan yıkıcı + `free(server)` çağırıyordu. `stopAsyncSerial()` ise `asyncSerialTaskFunc` hala `images` dizisini okurken belleği hemen serbest bırakıyordu.
   - *Çözüm:* `server` için NULL kontrolü ve `delete server` uygulandı; `stopAsyncSerial()` içinde görevin sonlanması (`asyncSerialTask == NULL`, en fazla 500 ms) beklenmeden tamponlar serbest bırakılmıyor.

---

## 3. P1 / P2: Donmalar, Çıkılamayan Menüler, Bellek ve Donanım Güvenliği

1. **2 Tuşlu StickS3 (`HAS_2_BUTTONS`) Çıkış Tuzakları ve Tuş Gecikmeleri:**
   - *Kök neden:* `include/precompiler_flags.h` yanlışlıkla `HAS_2_BUTTONS` varken `HAS_3_BUTTONS` da tanımlıyordu. Üstelik `src/main.cpp` okunmayan tuş bayraklarını `75 ms` sonra sıfırladığı için `700 ms` basılı tutma bekleyen döngüler (`sniffer.cpp`, `LoRaRF.cpp`, `loopOptions` hold-arc) asla tetiklenemiyordu. `hal_buttons_poll_2()` ise `tm` sayacını güncellemiyor ve ekran uyanırken `hal2Pending*` bayraklarını temizlemediği için uyandırma tıklamasını menüye hayalet basış olarak sızdırıyordu. `wakeUpScreen()` içindeki `vTaskDelay(200)` de `inputLock()` tutulurken tüm girişi donduruyordu.
   - *Çözüm:* `HAS_2_BUTTONS` altından `HAS_3_BUTTONS` kaldırıldı; `hal_buttons_poll_2()` düzeltildi; `wakeUpScreen()` bloklamayan `200 ms` `wakeCooldownUntil` penceresine geçirildi; `sniffer.cpp`, `LoRaRF.cpp`, `ble_common.cpp`, `ScrollableTextArea::show()`, `pn532ble.cpp`, `tururururu.cpp`, `EthernetMenu.cpp`, `BLE_Suite.cpp`, `gps_tracker.cpp`, `wardriving.cpp`, `rf_scan.cpp` ve `srix_tool.cpp` içindeki tüm uzun beklemeler `<=20 ms` `EscPress` yoklamasına bölündü. `channel_analyzer.cpp` ve `jam_detect.cpp` ise `NextPress`/`PrevPress` desteği kazandı.

2. **Çapraz Görev `InputHandler()` Yarışları ve WDT Donmaları:**
   - `audio_player.cpp`, `mic.cpp`, `clicker.cpp`, `u2f.cpp` ve `mic_js.cpp` içinden `taskInputHandler` ile yarışan tüm doğrudan `InputHandler()` çağrıları temizlendi.
   - `audio_player.cpp` boşta dönen `while (true)` döngülerine `vTaskDelay(pdMS_TO_TICKS(10))`, `ble_common.cpp` `yield()` döngüsüne `vTaskDelay(10)` eklendi.
   - `mic.cpp` içindeki sonsuz `portMAX_DELAY` I2S okuması `250 ms` zaman aşımına çekildi, OOM/`fft_init` kontrolleri eklendi, `GPIO_NUM_0` sıfırlaması sadece kullanan kartla sınırlandı ve I2S çakışmasını önlemek için mikrofon öncesi hoparlör durduruldu. `audio.cpp` içindeki `M5.Speaker` çağrıları `sys_i2c` kilidine alındı.

3. **Ekran Arka Işığı, Uyku ve Ayar Hataları:**
   - `src/hal/bright/bright.cpp`: `hal_bright_curve(0)` artık `pwm_min=40` yerine gerçek `0` (kapalı) döndürüyor; `Dim Time` ekranı gerçekten kapatıyor.
   - `src/core/display.cpp`: `panelSleep()` `USE_M5GFX` altında `M5.Display.sleep()` / `wakeup()` çağırıyor.
   - `src/core/settings.cpp`: `setSoundVolume()` ve `setGpsBaudrateMenu()` ham değer yerine `0..N-1` indeks geçiriyor; `gsetRotation()` `EscPress` ile iptal edilirse ayar kaydetmiyor; minimum parlaklık `%5` ile sınırlandı; `enableBLEAPI()` `radioHasMemForBle()` kontrolüne bağlandı; `setSleepMode()` uyanışında kalan hayalet tuş bayrakları `inputLock()` altında temizleniyor.

4. **Özyinelemeli Menü Yığın Sızıntısı ve Yanlış Pin Yazımı:**
   - `WifiMenu`, `RFIDMenu`, `IRMenu`, `RFMenu`, `OthersMenu`, `GpsMenu`, `NRF24` ve `FileMenu` (artı `qrcode_menu.cpp`) içindeki özyinelemeli `Back -> optionsMenu()` çağrıları `while (true)` döngüsüne dönüştürüldü; 16 KiB `loopTask` yığın taşması riski kaldırıldı.
   - `NRF24.cpp` içinde nRF24 preset seçerken yanlışlıkla `setCC1101Pins(...)` çağırıp CC1101 ayarlarını ezen satır kaldırıldı. `BleMenu.cpp` Disconnect işlemi `stopBLEStack()` ile değiştirildi.

5. **14+ Korumasız BLE Başlatma, RMT Panikleri ve Kaynak Sızıntıları:**
   - `BLE_Suite.cpp` (14 nokta), `wardriving.cpp`, `ble_api.cpp`, `ble_sniffer.cpp`, `ble_ninebot.cpp`, `PN532KillerTools.cpp` ve `ble_js.cpp` içindeki tüm korumasız `NimBLEDevice::init` / `BLEDevice::init` çağrıları `radioHasMemForBle()` + `radioSafeBleInit()` kapısına bağlandı.
   - `rf_spectrum.cpp` ve `record.cpp` içindeki panik üreten `ESP_ERROR_CHECK(rmt_...)` ve `assert()` çağrıları temiz hata yönetimine çevrildi; `rf_utils.cpp` `sdcardSPI.end()` yerine `closeSdCard()` kullanıyor.
   - `rfid125.cpp` çıkışta sızan `HardwareSerial` `_stream` nesnesini siliyor; `fm.cpp` başarısız `fm_setup()` sonrası takılı kalmıyor.
   - `sd_functions.cpp`: `copyToFs` önce boş alan kontrolü yapıp `malloc` NULL kontrolü ve dosya kapatma garantisi veriyor; `deleteFromSd` özyinelemeden döngüsel (iterative) silmeye çevrildi; `createNewFile` uzantısız dosya adlarını koruyor.

6. **Wire Tools Alt Menülerinden Çıkamama (`Esc` Yutulması):**
   - *Kök neden:* `uart_terminal.cpp`, `i2c_bus.cpp`, `spi_bus.cpp`, `jtag_scan.cpp`, `continuity.cpp`, `logic_analyzer.cpp` ve `sump_server.cpp` içindeki `while (!returnToMenu)` ayar döngüleri, `loopOptions()` çağrısının `Esc` basışında döndürdüğü `-1` değerini yok sayıyordu. `returnToMenu` yalnızca "Main Menu" seçeneğiyle değiştiği için `Esc` menüyü kapatmıyor, aynı alt menüyü yeniden çiziyordu (kullanıcı açısından "geri çıkılmıyor / takılıyor").
   - *Çözüm:* Yedi döngüde dönüş değeri `if (loopOptions(...) < 0) return;` olarak kontrol edildi. `Esc` artık her Wire Tools alt menüsünden tek adımda çıkarır; seri navigasyon (`nav esc`) ile cihaz üzerinde doğrulandı.

7. **Pin Ayar Menülerinde `Esc` Sonrası Bayat `opt` ve Pinin `-1`'e Düşmesi (`src/core/settings.cpp`):**
   - *Kök neden:* `setSPIPinsMenu`, `setUARTPinsMenu`, `setI2CPinsMenu`, `setSpeakerPinsMenu` ve `setMicPinsMenu` fonksiyonları `loopOptions()` dönüşünü hiç kontrol etmiyordu. `Esc` ile çıkıldığında `opt` değişkeni bir önceki seçimde kalıyor, `RELOAD` etiketi pin listesine geri dönüyor ve "Main Menu" dalı çalışmadığı için fonksiyon sonlanmıyordu. Pin listesinde `Esc` basıldığında ise `sel` `GPIO_NUM_NC` (`-1`) olarak uygulanıp geçerli pin yapılandırması bozuluyordu. Kullanıcının "ayarlarda takılıyor / geri çıkılmıyor" şikâyetinin ikinci kök nedeni.
   - *Çözüm:* Her `RELOAD` bloğunun başında `opt = 0` sıfırlandı; üst menüde `if (loopOptions(options) < 0) return;`, pin listesinde `if (loopOptions(options, index) < 0) goto RELOAD;` eklendi. `Esc` artık pini değiştirmeden menüden çıkar; cihazda 5/5 doğrulandı.

8. **Saat / Zaman Dilimi Menüsünde `Esc` Sonrası İstenmeyen NTP Taraması (`src/core/settings.cpp`):**
   - *Kök neden:* `setClock()` içindeki ilk `loopOptions()` dönüşü yok sayılıyordu. `Esc` ile çıkıldığında `bruceConfig.automaticTimeUpdateViaNTP` bayrağına göre zaman dilimi listesi açılıyor veya WiFi taraması başlıyordu.
   - *Çözüm:* `if (loopOptions(options) < 0) return;` eklendi; manuel saat ayarında saat/dakika/AM-PM adımlarının her biri `Esc` ile iptal edilebilir hale getirildi.

9. **`UI Color` Yeşil Kanalında Statik Dizi Taşması (`src/core/settings.cpp`):**
   - *Kök neden:* `setCustomUIColorSettingMenu` içindeki `static uint16_t colorStorage[32]` dizisi, yeşil kanalda (`rgb == 2`) 33 seçenek (`0` + 32 tek adım) üretildiğinde bir eleman taşıyordu. Bu, `.bss` üzerinde komşu değişkenleri bozarak rastgele renk/çökme davranışına yol açabilen tanımsız davranıştır.
   - *Çözüm:* Dizi `colorStorage[64]` olarak boyutlandırıldı.

10. **`MAC addr: 00:00:00:00:00:00` — WiFi Açılmadan MAC Okuma (`src/core/utils.cpp`, `src/core/serial_commands/util_commands.cpp`, `src/core/configPins.h`):**
    - *Kök neden:* `info` CLI komutu ve `About` ekranı `WiFi.macAddress()` kullanıyordu; WiFi sürücüsü başlatılmadığında bu API sıfır döndürür. eFuse tabanlı `getMacAddress()` ise `configPins.cpp` içinde tanımlı olmasına rağmen header'da bildirilmemişti.
    - *Çözüm:* `configPins.h` içine `String getMacAddress();` bildirimi eklendi ve iki çağrı yeri eFuse okuyan sürümle değiştirildi. Cihazda doğrulandı: `MAC addr: 14:C1:9F:D5:41:78`.

11. **Uzak Menü (Serial CLI / WebUI / App) Ömür Hatası ve Bayat Menü (`src/core/display.cpp`):**
    - *Kök neden:* `loopOptions()` yerel bir `std::vector<Option>` ile çağrıldığında global `::options`'a kopyalıyordu. Bu kopya, menü fonksiyonunun yığın çerçevesine bağlı lambdaları tutuyordu; fonksiyon dönünce global liste sarkan (dangling) `std::function`'lar barındırıyordu. Ayrıca menüden çıkıldığında global liste güncellenmediği için uzak taraf önceki menüyü gösteriyor ve yanlış indekse seçim gönderiyordu.
    - *Çözüm:* `loopOptions()` içine RAII `GlobalOptionsGuard` eklendi: girişte çağıranın menüsü saklanır, yerel menü yayınlanır, dönüşte çağıranın menüsü geri yüklenir. Böylece uzak taraf her zaman ekranda gerçekten açık olan menüyü görür ve sarkan lambda kalmaz.

12. **`Esc` Sonrası Menünün Kendini Yeniden Açması (Sonsuz Döngü) — 8 Nokta:**
    - *Kök neden:* `loopOptions()` `Esc`'te `-1` döndürürken aşağıdaki çağrı yerleri yalnızca `returnToMenu` bayrağını kontrol ediyordu; `Esc` bayrağı değiştirmediği için menü yeniden çiziliyordu:
      `main_menu.cpp` (`goto RESTART`), `ARPScanner.cpp` (`goto ScanHostMenu`), `ducky_typer.cpp` (medya menüsü `goto reMenu`), `wifi_atks.cpp` (2 yer: `goto AGAIN`, hedef menüsü), `netcut.cpp` (`goto DeviceListMenu`), `nrf_mousejack.cpp` (`while (inList)`), `custom_ir.cpp` (`selectRecentIrMenu` / `otherIRcodes` / dosya modu menüsü), `rf_utils.cpp` (`selectRecentRfMenu`), `TV-B-Gone.cpp`, `fm.cpp` (frekans seçici), `ir_read.cpp` (kayıt hedefi ve dosya çakışması), `webInterface.cpp` (WebUI çıkışı).
    - *Çözüm:* Her noktada dönüş değeri kontrol edildi (`if (loopOptions(...) < 0) return/break;` veya `goto` öncesi `index < 0` kontrolü). `FM` ve `TV-B-Gone` için `Esc` artık yayın başlatmıyor; `WebUI` `Esc` ile sunucuyu kapatıyor.

13. **Wire Tools Rezerve Pin Koruması ve Dahili DRAM Tasarrufu:**
   - `wire_tools.h`, `jtag_scan.cpp`, `continuity.cpp`: ESP32-S3 Flash/PSRAM (`26..37`), USB (`19..20`), LCD (`38..41, 45`) ve `sys_i2c` (`47..48`) pinlerini kara listeye alan `wireIsReservedPin()` eklendi; `ibutton.cpp` `<= 0` pinleri engelliyor.
   - `src/modules/wifi/deauther.cpp`: `getVendorFromMAC` OUI tablosu `.dram0.bss` yerine `static constexpr` ile Flash `.rodata` bölümüne alındı.

14. **BLE API Açıldığında USB Konsolunun Ölmesi ve Teardown Çökmesi (`src/modules/ble_api/`):**
    - *Kök neden (ölü konsol):* `BLE_API::setup()` içinde `serialDevice = &serial_service;` satırı USB konsolunu BLE servisine yönlendiriyordu. Cihaz çökmüş gibi görünüyordu; yanıtlar BLE tarafına yazılıyordu.
    - *Kök neden (teardown):* İkinci `Toggle BLE API` basışında `end()` sırası NimBLE'ı bozuyordu ve cihaz sessizce `abort()` ediyordu. `BatteryService` görev tutamacı çift oluşturuluyor/silinmiyordu.
    - *Çözüm:* `include/SerialDevice.h` içine `TeeSerialDevice` eklendi — çıktıyı hem USB hem BLE'ye dağıtır, girişi veri olan taraftan okur, her yazımda `secondary->available()` çağırarak BLE TX kuyruğunu pompalar. `BLE_API::setup()`/`end()` yeniden girişe karşı korumalı; yıkım sırası `advertising stop()` → `disconnect()` → servis `end()`leri → `bleConsole` silme → `serialDevice = &USBserial` → `BLEDevice::deinit(true)`. `BatteryService::end()` görev tutamacını silip `nullptr` yapıyor.
    - *Doğrulama:* Dört ardışık aç/kapa döngüsü temiz; heap `134235 → 72719 → 134123 → 72531 → 134119` (sızıntı yok), her basışta USB CLI canlı.

15. **Banner'ların Menü Basışını Yutması (`src/core/display.cpp`, `src/core/settings.cpp`):**
    - *Kök neden:* `displayInfo/Warning/Error/Success/TextLine(..., true)` fonksiyonları `while (waitKeyPress && !check(AnyKeyPress))` ile bekliyordu. Sıradaki `option` komutu banner'ı kapatıp menü aksiyonunu hiç çalıştırmıyordu; ikinci/üçüncü toggle "sessiz" görünüyordu.
    - *Çözüm:* Ortak `waitStripeDismiss(bool)` yardımcısı: `USE_DUMMY_TFT` koruması, `delay(200)`, `while (waitKeyPress && !check(AnyKeyPress) && !check(EscPress))`, ardından basışı tüketen iki `check()`. `enableBLEAPI()` banner'larından `waitKeyPress` kaldırıldı.

16. **`Esc` Sonrası İstenmeyen NTP Taraması ve Statik Dizi Taşması (`src/core/settings.cpp`):**
    - `setClock()` içinde `loopOptions(options)` dönüşü yok sayılıyordu; `Esc` NTP taramasını başlatıyordu. Manuel saat ayarında saat/dakika/AM-PM adımlarının her biri artık `Esc`'te erken dönüyor.
    - `setCustomUIColorSettingMenu` içindeki `static uint16_t colorStorage[32]` yeşil kanalda 33 eleman üretiyordu (`.bss` taşması). `[64]` yapıldı.

17. **`MAC addr: 00:00:00:00:00:00` (`src/core/configPins.h`, `src/core/utils.cpp`):**
    - *Kök neden:* `info` CLI komutu ve `showDeviceInfo()` `WiFi.macAddress()` kullanıyordu; WiFi açılmadan bu değer sıfır döner.
    - *Çözüm:* `configPins.cpp` içinde zaten var olan eFuse tabanlı `getMacAddress()` için `configPins.h`'ye bildirim eklendi; iki çağrı yeri bu sürüme çevrildi. Cihazda doğrulandı: `14:C1:9F:D5:41:78`.

18. **`ClockMenu::showSubMenu()` `Esc` Yutması (`src/core/menu_items/ClockMenu.cpp`):**
    - `loopOptions(options)` dönüşü kontrol edilmiyordu; `Esc` saat menüsünü yeniden açıyordu. `if (loopOptions(options) < 0) return;` eklendi.

19. **nRF24 Bilgi Ekranının `Esc` ile Kapanmaması (`src/modules/NRF24/nrf_common.cpp`):**
    - `nrf_info()` yalnızca `check(AnyKeyPress)` bekliyordu. `while (!check(AnyKeyPress) && !check(EscPress))` yapıldı; sonrasında iki `check()` ile basış tüketiliyor.

20. **About Ekranında BruceEvolution Kimliği (`src/core/utils.cpp`):**
    - `showDeviceInfo()` artık `BRUCE_EVOLUTION` tanımlıyken `BruceEvolution: v0.1` + `Based on Bruce: 1.17` satırlarını yazıyor; stok Bruce derlemesinde eski `Bruce Version:` satırı korunuyor.

21. **iBeacon Açıldığında Cihazın Çökmesi (`src/modules/ble/ble_spam.cpp`):**
    - *Kök neden:* `ibeacon()` döngüsü her 20 ms'de bir `pAdvertising->start()` çağırıyordu. NimBLE host görevi bu hızda start/stop yığını kaldıramadı ve `nimble_host` görevinde stack overflow verdi (coredump ile doğrulandı). Ayrıca BT interface MAC'i `BLEDevice::init()` çağrılmadan **önce** yazılıyordu; yarı yapılandırılmış denetleyici ilk reklamda çöküyordu.
    - *Çözüm:* Reklam bir kez başlatılıp tutuluyor; döngü yalnızca tuş kontrolü yapıyor. MAC, `radioSafeBleInit()` sonrasına taşındı. `BLEDevice::deinit()` sonrası 120 ms bekleme eklendi — çağıranın sonraki komutu yıkım tamamlanmadan gelmiyor.
    - *Doğrulama:* Cihaz iBeacon açıkken canlı kalıyor, `nav esc` ile ana menüye dönüyor, sonrasında `info` yanıt veriyor.

22. **`setBleMac()` Base MAC'i Kalıcı Olarak Eziyordu (`src/modules/badusb_ble/ducky_typer.cpp`) — KRİTİK:**
    - *Kök neden:* Kod `#ifdef ESP_MAC_BT` ile dal seçiyordu, ancak `ESP_MAC_BT` bir **enum sabiti**, önişlemci makrosu değil. Koşul her zaman false olduğu için `#else` dalındaki `esp_base_mac_addr_set(mac)` çalışıyordu. Bu, çipin **base MAC'ini** çalışma zamanında kalıcı olarak değiştiriyordu.
    - *Etki:* `configPins.cpp` cihaz ayarlarını `brucePins.conf` içinde MAC adresi anahtarıyla saklıyor (`obj[getMacAddress()]`). Base MAC değişince kayıtlı pin haritası "başka cihaz" sanılıp yok sayılıyor; kullanıcı pin ayarlarının kendiliğinden sıfırlandığını görüyordu. Ayrıca `info` çıktısındaki MAC, BLE modülü kullanıldıktan sonra `14:C1:…` yerine `88:3B:…` (Logitech OUI) gösteriyordu.
    - *Çözüm:* `#ifdef` kaldırıldı; her zaman `esp_iface_mac_addr_set(mac, ESP_MAC_BT)` çağrılıyor. Yalnızca BT arayüz MAC'i değişiyor, base MAC ve dolayısıyla kayıtlı ayarlar korunuyor.
    - *Doğrulama:* `Bad BLE` açılıp kapatıldıktan sonra `info` MAC'i değişmedi: `14:C1:9F:D5:41:78` (öncesi ve sonrası aynı).

23. **BLE API Açıkken BLE Menüsü Açılınca 60 Saniye Sonra Panic (`src/core/radio_mem.h`, `src/modules/ble_api/services/BatteryService.cpp`) — KRİTİK:**
    - *Kök neden:* BLE API kendi NimBLE sunucusunu ve battery characteristic'ini kurup 60 saniyede bir `setValue()` çağıran bir görev başlatıyordu. API açıkken BLE menüsü (Bad BLE, BLE Keyboard, Ninebot, Presenter) aynı NimBLE yığınını kendi teardown'ı ile söküyor; API bunu bilmediği için battery görevi serbest bırakılmış GATT belleğine yazıyordu. Coredump: `Guru Meditation … StoreProhibited`, `NimBLEAttValue::setValue` ← `battery_handler_task` (`BatteryService.cpp:17`).
    - *Çözüm:* `radioSafeBleInit()` girişine merkezi koruma eklendi: BLE API çalışıyorsa önce `enableBLEAPI()` ile kapatılıyor (görev silinir, sunucu sökülür), sonra menü kendi yığınını kuruyor. API daha sonra kullanıcı tarafından yeniden açılabilir.
    - *Doğrulama:* BLE API ON → Bad BLE → çık → 75 saniye bekle (eski görev tetiklenme süresi) → cihaz canlı, coredump `0`. Tam 48 menü sweep'i sonrası coredump yine `0`.

24. **Ninebot Cihaz Listesinde `Esc` Menüden Çıkmıyordu (`src/modules/ble/ble_ninebot.cpp`):**
    - *Kök neden:* Cihaz listesi `loopOptions(deviceSelection)` dönüşü yok sayılıyordu. `Esc` listeyi kapatıyor, `returnToMenu` false kaldığı için dıştaki `while (!check(EscPress))` yeniden tarama başlatıyor ve aynı liste geri geliyordu; kullanıcı için menü "donmuş" görünüyordu.
    - *Çözüm:* `if (loopOptions(deviceSelection) < 0 || returnToMenu) return;` — `Esc` artık Ninebot'tan çıkıp Bluetooth menüsüne dönüyor.
    - *Doğrulama:* Ninebot aç → `Esc` → `Actual Menu: Bluetooth` → `Esc` → `Main Menu`.

### 3.1 Bütünsel Menü/Çökme Taraması (v0.1 final)

Cihaz üzerinde 48 menü yolu açılıp her birinde `Esc` ×3 sonrası `info` ile canlılık doğrulandı:

```
OK: 48
BAD: []
```

Sweep sonrası coredump bölgesi (`0x7F0000`, 64 KB) tamamen boş — hiçbir panic kaydı yok.

---

## 4. Doğrulanmış v0.1 Derleme Metrikleri ve SHA-256 Özetleri

PlatformIO ve `esp-idf-size` çıktılarıyla doğrulanan final `v0.1` derleme sonuçları (tüm hedefler `-t build-firmware` ile hatasız üretilmiştir):

| Hedef Ortam | Birleşik `.bin` Boyutu | `firmware.bin` | PIO Flash (8 MB) | PIO RAM (`.data+.bss`) | DIRAM Kullanılan / Boş (341,760 B) | SHA-256 (`Bruce-<env>.bin`) |
| :--- | ---: | ---: | ---: | ---: | ---: | :--- |
| **`m5stack-sticks3` (Stok)** | `4,809,936 B` | `4,744,400 B` | `4,743,859 B` (`%56.6`) | `131,948 B` (`%40.3`) | — | `95e52a3a095a2319063c967505039217a231993ac638da445259b18a3bb4c356` |
| **`m5stack-sticks3-evolution` (`0.1`)** | `4,727,840 B` | `4,662,304 B` | `4,661,755 B` (`%55.6`) | `130,700 B` (`%39.9`) | — | `f8a311ec46e86dfd387fb372416dd435012e0e6408177a6be6a6fb581af6b431` |
| **`m5stack-sticks3-evolution-lite` (`0.1`)** | `2,846,720 B` | `2,781,184 B` | `2,780,671 B` (`%33.1`) | `114,700 B` (`%35.0`) | — | `4d9a06d88e4ca413e3a3e53625fd4098177f61fcbb78284ef87502ddc75f3ec2` |

- `m5stack-sticks3-evolution-lite`, M5Launcher `bruce1` (`4,325,376 B`) yuvasında `1,478,656 B` boş alan bırakır.
- İkili dosya içi sürüm doğrulaması: `m5stack-sticks3-evolution` ve `m5stack-sticks3-evolution-lite` için `0.1` (`BruceEvo-0.1`).
