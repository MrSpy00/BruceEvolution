<div align="center">

<img src="docs/assets/bruceevolution-banner.png" alt="BruceEvolution — M5StickS3 ESP32-S3 firmware" width="100%">

**M5StickS3 (ESP32-S3-PICO-1-N8R8) için kararlı, tam özellikli ve kaynak koddan derlenen Bruce Firmware dağıtımı**

[![Release: v0.2](https://img.shields.io/badge/Release-v0.2-brightgreen.svg)](https://github.com/MrSpy00/BruceEvolution/releases/latest)
[![Web Flasher](https://img.shields.io/badge/Flash%20instantly-aegisFlasher-8b5cf6.svg)](https://www.everythinghub.com.tr/tools/aegisflasher?flash=https%3A%2F%2Fgithub.com%2FMrSpy00%2FBruceEvolution%2Freleases%2Flatest%2Fdownload%2FBruceEvolution-m5stack-sticks3.bin&offset=0x0&erase=1)
[![License: AGPL v3](https://img.shields.io/badge/License-AGPLv3-blue.svg)](LICENSE)
[![Upstream: BruceDevices/firmware v1.17](https://img.shields.io/badge/Upstream-Bruce%20v1.17-red.svg)](https://github.com/BruceDevices/firmware/releases/tag/1.17)
[![Platform: ESP32-S3](https://img.shields.io/badge/Target-M5StickS3%20(8MB%20Flash%20%2F%208MB%20OPI%20PSRAM)-007acc.svg)](boards/m5stack-sticks3/m5stack-sticks3.ini)

<p>
  <a href="#turkce">
    <img src="docs/assets/flag-tr.svg" width="22" height="15" alt="Türkçe" /> <b>Türkçe</b>
  </a>
  &nbsp;&nbsp;|&nbsp;&nbsp;
  <a href="#english">
    <img src="docs/assets/flag-gb.svg" width="22" height="15" alt="English" /> <b>English</b>
  </a>
</p>

**aegisSoft** ([aegissoft.com.tr](https://aegissoft.com.tr)) · **MrSpy00** ([github.com/MrSpy00/BruceEvolution](https://github.com/MrSpy00/BruceEvolution))

**⚡ Tarayıcıdan flashla / Flash from your browser:** [Tam sürüm / Full](https://www.everythinghub.com.tr/tools/aegisflasher?flash=https%3A%2F%2Fgithub.com%2FMrSpy00%2FBruceEvolution%2Freleases%2Flatest%2Fdownload%2FBruceEvolution-m5stack-sticks3.bin&offset=0x0&erase=1) &nbsp;·&nbsp; [Lite](https://www.everythinghub.com.tr/tools/aegisflasher?flash=https%3A%2F%2Fgithub.com%2FMrSpy00%2FBruceEvolution%2Freleases%2Flatest%2Fdownload%2FBruceEvolution-m5stack-sticks3-lite.bin&offset=0x0&erase=1)

</div>

---

## Dokümantasyon Dizini / Documentation Index

| Rehber / Guide | Kapsam / Scope |
| :--- | :--- |
| [docs/HARDWARE-AND-WIRING.md](docs/HARDWARE-AND-WIRING.md) | M5StickS3 pin haritası, Hat2-Bus 16P, CC1101 / nRF24 / SD / PN532 / GPS bağlantıları, donanım güvenlik kuralları ve sorun giderme |
| [docs/NRF24-WIRING.md](docs/NRF24-WIRING.md) | **nRF24L01+PA+LNA adım adım bağlantı rehberi:** Hat2 pin numaraları, kapasitör lehimleme, şema, doğrulama ve sık yapılan hatalar |
| [docs/CONTROLS-AND-MENUS.md](docs/CONTROLS-AND-MENUS.md) | 2 tuşlu (`SEL=G11`, `DW=G12`) kontrol rehberi, tüm menüler, ayar tuzakları ve Serial CLI komutları |
| [docs/BUILD-FLASH-RECOVERY.md](docs/BUILD-FLASH-RECOVERY.md) | PlatformIO derleme adımları, `esptool` 8 MB yedekleme/silme/flashlama, LittleFS kurtarma ve Web Flasher |
| [docs/BUGS-AND-OPTIMIZATIONS.md](docs/BUGS-AND-OPTIMIZATIONS.md) | `v0.1` kök nedenli hata düzeltmeleri, P0/P1/P2 kararlılık yamaları, bellek kazanımları ve SHA-256 tablosu |
| [docs/COMPARISON.md](docs/COMPARISON.md) | BruceEvolution v0.1 vs resmi Bruce 1.17 vs Apead 1.16.1: boyut, RAM, boot, menü gecikmesi, kararlılık ve özellik karşılaştırması (TR/EN) |
| [docs/LAUNCHER-CATALOG.md](docs/LAUNCHER-CATALOG.md) | M5Launcher kataloğuna (`catalog.html`) ekleme: LauncherHub kaydı, `merged` format, cover görseli, kime ulaşılır, sürüm güncelleme |
| [NOTICE.md](NOTICE.md) | Upstream Bruce atfı, AGPL yükümlülükleri ve 1.17'ye göre yapılan değişikliklerin özeti |

---

<a id="turkce"></a>

## <img src="docs/assets/flag-tr.svg" width="22" height="15" alt="Türkçe" /> Türkçe Dokümantasyon

### 1. Proje Hakkında ve Kaynak Kod Yaklaşımı

**BruceEvolution**, [BruceDevices/firmware](https://github.com/BruceDevices/firmware) **v1.17** kararlı sürümü temel alınarak **M5StickS3** donanımı için geliştirilmiş, StickS3'e özel donanım/kararlılık yamaları ve bellek telemetrisi eklenmiş özel bir firmware dağıtımıdır. Resmi **AGPL-3.0** lisansı korunmuştur.

M5Launcher kataloğundaki `Apead` kaydı (`Bruce 1.16.1-m5stack-sticks3`) upstream **1.16.1** sürüm notlarını ve resmi `Bruce-m5stack-sticks3.bin` dosya adını taşır; indirme captcha ile korunduğu için ikili byte düzeyinde doğrulanmamıştır. BruceEvolution, hazır bir 1.16.1 imajını yamamak yerine doğrudan resmi **v1.17** kaynak kodundan derlenir; bu sayede en güncel radyo/protokol düzeltmeleri, derleme zamanı bayrak kontrolü, temiz yama yönetimi ve modüler geliştirme esnekliği korunur.

### 2. BruceEvolution v0.2 Özellikleri ve Düzeltmeleri

Stok `[env:m5stack-sticks3]` ortamı karşılaştırma referansı olarak tamamen dokunulmadan korunur; tüm BruceEvolution iyileştirmeleri `#ifdef BRUCE_EVOLUTION` koruması, StickS3 kararlılık düzeltmeleri ve seçici `dev` dalı yamaları ile uygulanır (tam liste için [BUGS-AND-OPTIMIZATIONS.md](docs/BUGS-AND-OPTIMIZATIONS.md)):

- **v0.2 — BLE doğruluk ve yeni saldırı modülü:**
  - **BLE Death Attack (yeni):** Bluetooth menüsünde tek tuşla erişilen bağımsız modül. `Sweep` (nRF24 ile 37/38/39 reklam kanallarında atlamalı taşıyıcı), `Link Drop` (bağlan → 120 ms tut → düşür), `Flood` (seri bağlantı denemesi) ve `Mass` (taramadaki tüm cihazlara drop + flood). Süre 10/20/30/60 s seçilebilir; rapor yalnızca radyonun gerçekten yaptığını yazar. Seri CLI: `evo_ble_death sweep|drop|flood|mass [saniye]`.
  - **Tarama kapsamı (kök neden):** Eski kod aktif + pasif iki ayrı `getResults(duration, false)` çağrısı yapıyordu; NimBLE 2.5.1'de bu çağrı her seferinde `clearResults()` çalıştırdığı için ikinci tarama birincinin tüm sonuçlarını siliyordu. Tek kesintisiz aktif taramaya geçildi, `setMaxResults(0xFF)` ve `SCAN_INT=100` / `SCAN_WINDOW=99` duty cycle uygulandı. Ölçüm: aynı odada 2–3 cihazdan **5–6 cihaza**.
  - **Canlı tarama sayacı:** `Scanning 4s left — 7 found` biçiminde 200 ms'de bir güncellenen geri sayım; cihaz sayısı tarama sürerken canlı artar.
  - **İsim / MAC tutarlılığı:** `ScannerData` anlık görüntü önbelleği artık `dataVersion` ile doğrulanıyor (eskiden 1 saniye "taze" sayılıyordu ve sonradan çözülen isim ekrana hiç ulaşmıyordu). `bleResolveGattIdentity()` başarısız bağlantıda istemciyi silip yeniden oluşturuyor, standart servisler boşsa tüm servis listesini tarıyor ve model adını isim olarak kullanıyor. Reklam etiketi artık servis UUID'lerinden de türetiliyor (A2DP/HFP → Audio/Headset, HID 0x1812, 0x180F → Sensor).
  - **BLE Scan menüsü de GATT çözer:** Reklamda isim yayınlamayan cihazlar için Bağımsız `BLE Scan` menüsünde de GATT üzerinden isim okunur; artık çıplak MAC listelenmiyor.
  - **BLE adres tipi koruması:** `DeviceInfo` → `SelectedDevice` → `NimBLEAddress` zinciri boyunca `addressType` taşınır; rastgele (resolvable) adresli cihazlara PUBLIC zorlanması kaldırıldı.
  - **Saat / UTC:** `updateClockTimezone()` NTP hatasını yok sayıp saati 1970'e veya bayat değere çekiyordu; artık ağ yoksa erken çıkar, `begin()` yalnızca bir kez açılır, offset `update()` öncesi uygulanır, başarısız senkronda mevcut saat korunur ve makul olmayan epoch (`< 1600000000`) yok sayılır. `wg.cpp` saat dilimini zorla Japonya'ya (JST) çeken `configTime(9*60*60, …)` çağrısı kullanıcı offsetine çevrildi. Zaman dilimi tablosundaki olmayan `UTC+0.5 (Tehran)` girdisi kaldırıldı, eksik `UTC-3.5 (Newfoundland)` eklendi.
  - **nRF24 kanal atlama:** `updateBLEJammer()` tanımlıydı ama hiçbir yerden çağrılmıyordu; yani `HOP_ADV` / `HOP_ALL` modları tek frekansta kalıyordu. Jammer menüsü ve Death Sweep artık her turda çağırır, ekranda gerçek kanal ve süre gösterilir.
  - **nRF24 güç profili (kapasitörsüz modül desteği):** `NRF24 > Power: Capacitor ok / No capacitor`. Kondansatörü olmayan PA+LNA modüller TX anında 3V3 rayını çökertip cihazı resetliyordu; yeni profil `PA_LOW` + genişletilmiş hop aralığı + 8 ms settle uygular ve modül SPI'dan düşerse 2 saniyede bir otomatik yeniden başlatır. Menü ilk açılışta bir kez sorar ve `/bruce.conf` içine kalıcı yazar. Seri CLI: `evo_nrf [status|cap|nocap]`. Ayrıntı: [docs/NRF24-WIRING.md](docs/NRF24-WIRING.md).
  - **Fiziksel pin dizilimi dokümantasyonu:** nRF24 (2×4, Nordic referans `J1` sırası), CC1101 (iki varyant), PN532 (üç varyant) ve SD kart modülleri için modül üzerindeki gerçek pin sırası, pin 1 tespiti (kare ped / süreklilik / diyot testi) ve yanlış topluluk şemaları uyarısı eklendi.
  - **Sahte "success" temizliği:** WhisperPair, FastPair, PIN brute-force, Auth Bypass, Jam & Connect, Advertising Spam, Audio ve HFP sonuçları artık yalnızca gerçek dönüş değerine göre raporlanır. WiFi modüllerindeki tüm `displaySuccess` çağrıları denetlendi; hepsi gerçek işlem sonucuna bağlı.
- **v0.1 — StickS3 kararlılık temeli:**

- **Yukarı Akış (`dev`) StickS3 Düzeltmeleri (Cherry-Pick):**
  - **PR #3082 (`1c8b2d8d`):** Paylaşılan SPI veriyolunda SD kart zaman aşımı sonrası kurtarılamayan kilitlenme düzeltmesi, CS bırakılırken `MISO` serbest bırakma için `0xFF` saat darbesi ve `USBSerial::vprintf` yığın işaretçisi hatasının giderilmesi.
  - **PR #3092 (`e07c48bd`):** Çekme dirençli (`1 kOhm`) paylaşılan SPI hatlarında `sdWait()` 2x `0xFF` boşta kontrolü ve `sdWriteSector()` (`CMD24`) yazma meşguliyet beklemesi.
  - **PR #3139 (`2d2a9e69`):** PSRAM'li ESP32-S3 kartlarda sahte `"Low RAM: free WiFi/SD first"` hatalarını önleyen iki katmanlı DMA bellek koruması (`src/core/radio_mem.h`), güvenli `NimBLEDevice::init()` sarmalayıcısı (`radioSafeBleInit`) ve Wi-Fi/BLE eşzamanlı çalışma yönetimi.
- **StickS3 P0/P1 Donanım, Kilitlenme ve Çıkış Düzeltmeleri:**
  - **`sys_i2c` ve `ES8311` Düzeltmesi:** `boards/m5stack-sticks3/interface.cpp` içindeki `Wire1.begin(47, 48)` çift sürücü çakışması kaldırılıp `M5.In_I2C` ile tek kilitli `sys_i2c` veriyoluna geçildi, `ES8311` kapatma dizisi düzeltildi ve şarj sırasında gereksiz `EXT_5V` açılması engellendi.
  - **Deep Sleep ve IR 5V Boost:** Yanlış `DEEPSLEEP_WAKEUP_PIN=39` (`TFT_MOSI`) değeri geçerli RTC pini `11` (`SEL_BTN`) olarak düzeltildi; `IRMenu.cpp` içindeki 5V IR boost için `-DARDUINO_M5STICK_S3=1` etkinleştirildi.
  - **IR RX Parazit ve ISR Düzeltmesi (Issue #2730 / #2960):** `src/modules/ir/ir_read.cpp` içinde `G42` alıcı hattı için `INPUT_PULLUP` + `350 ms` açılış settle koruması eklendi ve çıkışta `irrecv.disableIRIn()` çağrıldı.
  - **LittleFS Dolu Açılış Kurtarması (Issue #2848 / #2298):** `src/core/sd_functions.cpp` ve `src/main.cpp` içinde `checkLittleFsSize()` erken önyüklemede sonsuz tuş kilidine girmeden Seri CLI üzerinden temizlik yapılmasına izin verir.
  - **2 Tuşlu Çıkış ve Menü Kararlılığı:** `HAS_2_BUTTONS` altından hatalı `HAS_3_BUTTONS` takma adı kaldırıldı; `hal_buttons_poll_2()` uyandırma hayalet basışı giderildi; `wakeUpScreen()` bloklamayan pencereye alındı; 8 özyinelemeli menü döngüsel hale getirildi; BLE Spam, Sniffer, GPS, RF, RFID, LoRa, Audio ve Wire Tools içindeki donma, bellek sızıntısı ve rezerve GPIO riskleri kapatıldı.
  - **BLE Yığını ve MAC Güvenliği:** iBeacon reklam döngüsü tek seferlik reklama çevrildi; `setBleMac()` artık base MAC'i ezmiyor; BLE API pil görevi, BLE menüsü yığını söktüğünde ölü GATT belleğine yazmıyor (otomatik radio sahipliği devri); Ninebot cihaz listesi `Esc` ile kapanıyor.
  - **Wire Tools `Esc` Çıkış Düzeltmesi:** `UART Terminal`, `I2C Bus`, `SPI Bus`, `JTAG Scanner`, `Multimeter`, `Logic Analyzer` ve `SUMP Mode` ayar döngüleri `loopOptions()` dönüşündeki `-1` (`Esc`) değerini yok sayıp menüyü yeniden açıyordu; artık `Esc` her alt menüden tek adımda çıkar.
  - **Dahili DRAM Tasarrufu:** `src/modules/wifi/deauther.cpp` içindeki `oui_list` tablosu `.dram0.bss` yerine Flash `.rodata` üzerine alındı.
- **Özel Modül İskeleti ve Telemetri:** `src/modules/custom/` (`evo_diag.h`/`.cpp`), açılışta bellek özeti ve Seri CLI'da `evo_mem` komutu, `240x135` ekrana uygun minimal `BruceEvo` / `0.1` açılış ekranı.

### 3. Derleme Profilleri ve Yayın Dosyaları (`v0.2`)

| Ortam (`pio run -e ...`) | Yayın İkili Dosyası (sabit ad) | Sürüm | Özellik Kapsamı |
| :--- | :--- | :--- | :--- |
| `m5stack-sticks3` | — (yalnızca referans) | `dev` | Stok Bruce v1.17 referansı (dokunulmamış, dağıtılmaz) |
| `m5stack-sticks3-evolution` | `BruceEvolution-m5stack-sticks3.bin` (`Bruce-m5stack-sticks3-evolution.bin`) | `0.2` | **Tam özellikli** (WiFi, NimBLE, CC1101, nRF24, IR, Spectrum, WebUI, BadUSB, ESP-NOW, GPS, `ESP32-PsRamFS`, `mquickjs`, ES8311 Hoparlör+Mikrofon, NFC/RFID, WireGuard, LibSSH) + tüm Evolution yamaları + BLE Death Attack |
| `m5stack-sticks3-evolution-lite` | `BruceEvolution-m5stack-sticks3-lite.bin` (`Bruce-m5stack-sticks3-evolution-lite.bin`) | `0.2` | **Hafif (`LITE_VERSION=1`)**: `[env_light]` kütüphane seti + `M5Unified` + mikrofon/FFT + CC1101 + nRF24 + BLE + WiFi + WebUI (M5Launcher `bruce1` yuvasına uyumlu) |

> **Sabit asset adları:** Release dosyaları `BruceEvolution-m5stack-sticks3.bin` ve `BruceEvolution-m5stack-sticks3-lite.bin` adlarıyla yayınlanır. Bu sayede `releases/latest/download/<ad>` bağlantısı **her zaman en son sürümü** verir; web flasher, M5Launcher kataloğu ve dokümanlar sürüm numarası güncellemesi gerektirmez.

### 4. Doğrulanmış `v0.2` Derleme Ölçümleri

PlatformIO `espressif32@55.3.39` (ESP-IDF `v5.5.4-dirty`) ile doğrulanmış final `v0.2` değerleri:

| Metrik | `m5stack-sticks3-evolution` (`0.2`) | `m5stack-sticks3-evolution-lite` (`0.2`) | Stok `m5stack-sticks3` (referans) |
| :--- | ---: | ---: | ---: |
| **PIO RAM (`.data + .bss`)** | `130,820 B` (`%39.9`) | `114,700 B` (`%35.0`) | `132,084 B` (`%40.3`) |
| **PIO Flash (8 MB)** | `4,689,168 B` (`%55.9`) | `2,796,544 B` (`%33.3`) | `4,765,584 B` (`%56.8`) |
| **Birleşik `.bin` (`0x0`)** | `4,754,704 B` | `2,862,080 B` | `4,831,120 B` |

| Yayın Dosyası | SHA-256 |
| :--- | :--- |
| `BruceEvolution-m5stack-sticks3.bin` | yayın sırasında `SHA256SUMS.txt` içinde |
| `BruceEvolution-m5stack-sticks3-lite.bin` | yayın sırasında `SHA256SUMS.txt` içinde |

> Stok kolon, aynı kaynaktan alınan yerel referans derlemesidir. Resmi sürümle ölçülen karşılaştırma için [docs/COMPARISON.md](docs/COMPARISON.md).

### 5. M5StickS3 Donanım Özeti ve Modül Pinleri

Tüm harici SPI modülleri **`SCK = G5`, `MISO = G4`, `MOSI = G6`** hattını paylaşır. Detaylı Hat2-Bus 16P tablosu ve güvenlik kuralları için [docs/HARDWARE-AND-WIRING.md](docs/HARDWARE-AND-WIRING.md) dosyasına bakın.

| Modül | SCK | MISO | MOSI | CS / SS | GDO0 / CE | Notlar |
| :--- | :---: | :---: | :---: | :---: | :---: | :--- |
| **microSD Kart** | `5` | `4` | `6` | `7` | - | SD Card CS pini **`G7`** |
| **CC1101** | `5` | `4` | `6` | `2` | `3` (`GDO0`) | `GDO2` bağlı değil (`NC`) |
| **nRF24L01+PA+LNA** | `5` | `4` | `6` | `8` (`CSN`) | `1` (`CE`) | `VCC-GND` arasına **`10-47 µF`** kondansatör ekleyin (Wiki'deki `G7` notu hatalıdır). **Kondansatörsüzsen** `NRF24 > Power: No capacitor` profilini seçin — ayrıntı: [docs/NRF24-WIRING.md](docs/NRF24-WIRING.md) |
| **PN532 (SPI / I2C)** | `5` | `4` | `6` | `43` | - | Grove I2C modunda `SDA=G9, SCL=G10` |

### 6. Hızlı Başlangıç: Yedekleme, Derleme ve Flash

**Yöntem 0 — Tarayıcıdan (kurulum yok):** Chrome/Edge/Brave ile
[aegisFlasher — BruceEvolution](https://www.everythinghub.com.tr/tools/aegisflasher?flash=https%3A%2F%2Fgithub.com%2FMrSpy00%2FBruceEvolution%2Freleases%2Flatest%2Fdownload%2FBruceEvolution-m5stack-sticks3.bin&offset=0x0&erase=1)
adresini açın. Görsel her zaman **en son sürümü** çeker (`releases/latest/download/...`), 8 MB flash'ı siler ve `0x0` adresine yazar. Bağlantıda `offset` ve `erase` hazır gelir; tek yapmanız gereken **Bağlan** → portu seç → **Flaşlamayı Başlat**.

Ayrıntılı yönergeler ve kurtarma senaryoları [docs/BUILD-FLASH-RECOVERY.md](docs/BUILD-FLASH-RECOVERY.md) rehberinde yer alır:

```sh
git clone --recursive https://github.com/MrSpy00/BruceEvolution.git
cd BruceEvolution

# 1) Mevcut 8 MB Flash yedeği
esptool --chip esp32s3 --port <SERIAL_PORT> --baud 460800 --before no-reset --after no-reset read-flash 0x0 0x800000 m5sticks3_backup_8mb.bin

# 2) Tek parça .bin derleme
pio run -e m5stack-sticks3-evolution -t build-firmware

# 3) Temiz silme, yazma ve doğrulama (eski M5Launcher 0x7F0000 kalıntısını silmek için erase-flash önerilir)
esptool --chip esp32s3 --port <SERIAL_PORT> erase-flash
esptool --chip esp32s3 --port <SERIAL_PORT> --baud 921600 --before no-reset --after no-reset write-flash -z --flash-mode dio --flash-freq 80m --flash-size 8MB 0x0 Bruce-m5stack-sticks3-evolution.bin
esptool --chip esp32s3 --port <SERIAL_PORT> --baud 921600 --before no-reset --after watchdog-reset verify-flash 0x0 Bruce-m5stack-sticks3-evolution.bin
```

### 7. Sorumlu Kullanım ve Lisans

Bu firmware yalnızca yetkili olduğunuz ağlar, sistemler ve kendi test donanımlarınız üzerinde güvenlik araştırması ve eğitim amacıyla kullanılmalıdır. Resmi **AGPL-3.0** lisansı korunmuştur ([LICENSE](LICENSE)).

---

<a id="english"></a>

## <img src="docs/assets/flag-gb.svg" width="22" height="15" alt="English" /> English Documentation

### 1. Overview and Source-First Approach

**BruceEvolution** is a custom distribution of [BruceDevices/firmware](https://github.com/BruceDevices/firmware) built on top of **v1.17** for the **M5StickS3** (`ESP32-S3-PICO-1-N8R8`). It adds upstream `dev` stability cherry-picks, StickS3-specific hardware and crash fixes, safe internal DRAM optimizations, and runtime memory telemetry while keeping the **AGPL-3.0** license intact.

The `Apead` catalog entry (`Bruce 1.16.1-m5stack-sticks3`) carries upstream **1.16.1** release notes and the official `Bruce-m5stack-sticks3.bin` filename; its binary is captcha-gated, so it was not byte-verified here. BruceEvolution builds directly from upstream **v1.17** source instead of patching a prebuilt 1.16.1 image, keeping the newest radio/protocol fixes, compile-time control, clean patch management and modular development.

### 2. BruceEvolution v0.2 Features and Fixes

The stock `[env:m5stack-sticks3]` target stays untouched as a fallback baseline. See [docs/BUGS-AND-OPTIMIZATIONS.md](docs/BUGS-AND-OPTIMIZATIONS.md) for the full technical changelog:

- **v0.2 — BLE correctness and a new attack module:**
  - **BLE Death Attack (new):** Standalone entry in the Bluetooth menu. `Sweep` (nRF24 hopping carrier on advertising channels 37/38/39), `Link Drop` (connect → hold 120 ms → terminate), `Flood` (repeated connect attempts) and `Mass` (drop + flood against every scanned device). Duration selectable at 10/20/30/60 s. Reports only what the radio actually did. Serial CLI: `evo_ble_death sweep|drop|flood|mass [seconds]`.
  - **Scan coverage (root cause):** The old code ran an active *and* a passive `getResults(duration, false)` call; in NimBLE 2.5.1 that call clears the result vector every time, so the second scan discarded everything the first one found. Replaced with one continuous active scan, `setMaxResults(0xFF)` and a `SCAN_INT=100` / `SCAN_WINDOW=99` duty cycle. Measured: 2–3 devices → **5–6 devices** in the same room.
  - **Live scan counter:** `Scanning 4s left — 7 found`, repainted every 200 ms, so the device count visibly climbs while the window counts down.
  - **Name / MAC consistency:** `ScannerData`'s snapshot cache is now validated against `dataVersion` (it used to trust any cache younger than one second, so a name resolved later never reached the screen). `bleResolveGattIdentity()` recreates the client after a failed connect, sweeps every service when the standard ones are empty, and uses the model string as a name. Advertisement labels now also derive from service UUIDs (A2DP/HFP → Audio/Headset, HID 0x1812, 0x180F → Sensor).
  - **BLE Scan menu resolves GATT too:** the standalone `BLE Scan` menu now reads the GATT name for devices that advertise none, so it no longer lists a bare MAC.
  - **BLE address-type preservation:** `addressType` is carried through `DeviceInfo` → `SelectedDevice` → `NimBLEAddress`; forcing PUBLIC on resolvable-random devices is gone.
  - **Clock / UTC:** `updateClockTimezone()` used to ignore the NTP result and write 1970 or a stale value. It now exits early without a network, opens the socket once, applies the offset *before* `update()`, keeps the current time on a failed sync, and ignores implausible epochs (< 1600000000). `wg.cpp` no longer forces Japan Standard Time via `configTime(9*60*60, …)`; it uses the configured offset. The nonexistent `UTC+0.5 (Tehran)` entry was removed and the missing `UTC-3.5 (Newfoundland)` added.
  - **nRF24 channel hopping:** `updateBLEJammer()` was defined but never called, so `HOP_ADV` / `HOP_ALL` sat on one frequency. The Jammer menu and Death Sweep now pump it and show the real channel and elapsed time.
  - **nRF24 power profile (capacitor-less support):** `NRF24 > Power: Capacitor ok / No capacitor`. A PA+LNA module with no decoupling capacitor used to collapse the 3V3 rail and reset the board mid-TX. The new profile drops to `PA_LOW`, widens the hop spacing, adds an 8 ms settle and re-inits the radio every 2 s if it falls off the SPI bus. The menu asks once on first entry and persists the answer to `/bruce.conf`. Serial CLI: `evo_nrf [status|cap|nocap]`. Details: [docs/NRF24-WIRING.md](docs/NRF24-WIRING.md).
  - **Physical pin-layout documentation:** Real module-side pin order for nRF24 (2×4, Nordic reference `J1` order), CC1101 (two variants), PN532 (three variants) and SD-card readers, plus pin-1 identification (square pad / continuity / diode test) and a warning about incorrect community diagrams.
  - **Fake-success cleanup:** WhisperPair, FastPair, PIN brute-force, Auth Bypass, Jam & Connect, Advertising Spam, Audio and HFP now report only the real return value. Every `displaySuccess` call under the WiFi modules was audited; all of them depend on a real operation result.
- **v0.1 — StickS3 stability baseline:**

- **Upstream `dev` Cherry-Picks for StickS3:**
  - **PR #3082 (`1c8b2d8d`):** SPI SD remount recovery on timeout, trailing `0xFF` clock byte for clean `MISO` release, and `USBSerial::vprintf` stack-pointer fix.
  - **PR #3092 (`e07c48bd`):** `2x 0xFF` `sdWait()` idle check and `CMD24` (`sdWriteSector()`) busy polling on pulled-up shared SPI lines.
  - **PR #3139 (`2d2a9e69`):** Two-tier DMA memory guard (`src/core/radio_mem.h`), safe `radioSafeBleInit()`, and Wi-Fi/BLE coexistence on PSRAM ESP32-S3 boards.
- **StickS3 P0/P1 Hardware, Stability, and Exit Fixes:**
  - **`sys_i2c` and `ES8311` Collision Fix:** Removed duplicate `Wire1.begin(47, 48)` in `boards/m5stack-sticks3/interface.cpp`, unified on locked `M5.In_I2C` / `sys_i2c`, fixed `disabled_bulk_data` codec shutdown, and stopped `isCharging()` from turning `EXT_5V` on while on battery.
  - **Deep Sleep & IR 5V Boost:** Fixed invalid `DEEPSLEEP_WAKEUP_PIN=39` (`TFT_MOSI`) to RTC GPIO `11` (`SEL_BTN`) and enabled `-DARDUINO_M5STICK_S3=1` for `IRMenu.cpp` 5V IR TX boost.
  - **IR RX Pull-Up & Settle Guard (Issue #2730 / #2960):** Enabled `INPUT_PULLUP`, added a `350 ms` idle-HIGH settle check before arming ISR on `G42`, and called `irrecv.disableIRIn()` on exit in `src/modules/ir/ir_read.cpp`.
  - **LittleFS Full Boot-Deadlock Guard (Issue #2848 / #2298):** `checkLittleFsSize()` no longer blocks early boot indefinitely before `taskInputHandler` starts; Serial CLI stays accessible for recovery.
  - **2-Button Exit & Menu Stability:** Removed the erroneous `HAS_3_BUTTONS` alias under `HAS_2_BUTTONS`; fixed `hal_buttons_poll_2()` wake-tap bleed; made `wakeUpScreen()` non-blocking; converted 8 recursive menus to iterative loops; fixed exit traps, WDT busy loops, `InputHandler()` cross-task races, unguarded BLE init sites, `stopWebUi`/`tftLogger` UAF, `USB.~ESPUSB()` UB, and Wire Tools reserved GPIO safety.
  - **BLE Stack & MAC Safety:** iBeacon advertises once instead of restarting every 20 ms; `setBleMac()` no longer overwrites the base MAC; the BLE API battery task no longer writes into freed GATT memory when a BLE menu tears down the shared stack; Ninebot's device list exits on `Esc`.
  - **Safe Internal DRAM Optimization:** Moved `getVendorFromMAC()`'s `oui_list` in `src/modules/wifi/deauther.cpp` to Flash `.rodata` (`static constexpr`).
- **Custom Module Scaffold & Telemetry:** `src/modules/custom/` (`evo_diag.h`/`.cpp`), boot memory summary, `evo_mem` Serial CLI command, and compact `BruceEvo` `0.1` boot screen.

### 3. Build Profiles and Release Binaries (`v0.2`)

| Environment (`pio run -e ...`) | Release Binary (stable name) | Version | Scope |
| :--- | :--- | :--- | :--- |
| `m5stack-sticks3` | — (reference only) | `dev` | Reference stock Bruce v1.17 profile (not released) |
| `m5stack-sticks3-evolution` | `BruceEvolution-m5stack-sticks3.bin` (`Bruce-m5stack-sticks3-evolution.bin`) | `0.2` | **Full-featured** (WiFi, NimBLE, CC1101, nRF24, IR, Spectrum, WebUI, BadUSB, ESP-NOW, GPS, `ESP32-PsRamFS`, `mquickjs`, ES8311 Speaker+Mic, NFC/RFID, WireGuard, LibSSH) + all Evolution patches + BLE Death Attack |
| `m5stack-sticks3-evolution-lite` | `BruceEvolution-m5stack-sticks3-lite.bin` (`Bruce-m5stack-sticks3-evolution-lite.bin`) | `0.2` | **Ultra-lean (`LITE_VERSION=1`)**: `[env_light]` deps + `M5Unified` + Mic/FFT + CC1101 + nRF24 + BLE + WiFi + WebUI (fits M5Launcher `bruce1` slot) |

> **Stable asset names:** releases ship `BruceEvolution-m5stack-sticks3.bin` and `BruceEvolution-m5stack-sticks3-lite.bin`, so `releases/latest/download/<name>` always resolves to the newest build. The web flasher, M5Launcher catalog and docs never need a version bump.

### 4. Verified `v0.2` Build Benchmarks

Measured with PlatformIO `espressif32@55.3.39` (ESP-IDF `v5.5.4-dirty`):

| Metric | `m5stack-sticks3-evolution` (`0.2`) | `m5stack-sticks3-evolution-lite` (`0.2`) | Stock `m5stack-sticks3` (reference) |
| :--- | ---: | ---: | ---: |
| **PIO RAM (`.data + .bss`)** | `130,820 B` (`39.9%`) | `114,700 B` (`35.0%`) | `132,084 B` (`40.3%`) |
| **PIO Flash (8 MB)** | `4,689,168 B` (`55.9%`) | `2,796,544 B` (`33.3%`) | `4,765,584 B` (`56.8%`) |
| **Merged `.bin` (`0x0`)** | `4,754,704 B` | `2,862,080 B` | `4,831,120 B` |

> The stock column is a local reference build from the same source. Per-release checksums are published in `SHA256SUMS.txt`; see [docs/COMPARISON.md](docs/COMPARISON.md) for the measured comparison against the official release.

### 5. M5StickS3 Wiring Summary

All external SPI modules share **`SCK = G5`, `MISO = G4`, `MOSI = G6`**. Full Hat2-Bus 16P pinouts and hardware safety rules are documented in [docs/HARDWARE-AND-WIRING.md](docs/HARDWARE-AND-WIRING.md).

| Module | SCK | MISO | MOSI | CS / SS | GDO0 / CE | Notes |
| :--- | :---: | :---: | :---: | :---: | :---: | :--- |
| **microSD Card** | `5` | `4` | `6` | `7` | - | SD Card CS is **`G7`** |
| **CC1101** | `5` | `4` | `6` | `2` | `3` (`GDO0`) | `GDO2` unconnected (`NC`) |
| **nRF24L01+PA+LNA** | `5` | `4` | `6` | `8` (`CSN`) | `1` (`CE`) | Add a **`10-47 µF`** capacitor across `VCC-GND` (Bruce Wiki's `G7` pin note is incorrect). **No capacitor?** Use `NRF24 > Power: No capacitor` — see [docs/NRF24-WIRING.md](docs/NRF24-WIRING.md) |
| **PN532 (SPI / I2C)** | `5` | `4` | `6` | `43` | - | Grove I2C mode uses `SDA=G9, SCL=G10` |

### 6. Quick Start: Backup, Build, and Flash

**Option 0 — Browser (nothing to install):** open
[aegisFlasher — BruceEvolution](https://www.everythinghub.com.tr/tools/aegisflasher?flash=https%3A%2F%2Fgithub.com%2FMrSpy00%2FBruceEvolution%2Freleases%2Flatest%2Fdownload%2FBruceEvolution-m5stack-sticks3.bin&offset=0x0&erase=1)
in Chrome, Edge or Brave. The page always pulls the **newest** image via `releases/latest/download/...`, erases the 8 MB flash and writes it at `0x0`. The link already carries `offset` and `erase`; all you do is **Connect** → pick the port → **Start flashing**.

See [docs/BUILD-FLASH-RECOVERY.md](docs/BUILD-FLASH-RECOVERY.md) for full details and recovery steps:

```sh
git clone --recursive https://github.com/MrSpy00/BruceEvolution.git
cd BruceEvolution

# 1) Back up 8 MB flash
esptool --chip esp32s3 --port <SERIAL_PORT> --baud 460800 --before no-reset --after no-reset read-flash 0x0 0x800000 m5sticks3_backup_8mb.bin

# 2) Build merged binary
pio run -e m5stack-sticks3-evolution -t build-firmware

# 3) Clean erase, write, and verify (erase-flash clears stale 0x7F0000 M5Launcher coredump residue)
esptool --chip esp32s3 --port <SERIAL_PORT> erase-flash
esptool --chip esp32s3 --port <SERIAL_PORT> --baud 921600 --before no-reset --after no-reset write-flash -z --flash-mode dio --flash-freq 80m --flash-size 8MB 0x0 Bruce-m5stack-sticks3-evolution.bin
esptool --chip esp32s3 --port <SERIAL_PORT> --baud 921600 --before no-reset --after watchdog-reset verify-flash 0x0 Bruce-m5stack-sticks3-evolution.bin
```

### 7. Responsible Use and License

This firmware is intended strictly for authorized security research, education, and testing on your own hardware and networks. Licensed under [GNU Affero General Public License v3.0 (AGPL-3.0)](LICENSE).
