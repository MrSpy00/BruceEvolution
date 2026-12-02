# BruceEvolution Faz-2 Yol Haritası ve Teknik Araştırma

Bu belge, BruceEvolution v0.1 kararlı temelinin ardından Faz-2 için planlanan yeni güvenlik modüllerini, `135×240 ST7789P3` ekran üzerinde 60 FPS Flipper kalitesinde arayüz mimarisini, tam Türkçe (`TR`) yerelleştirmeyi ve özelleştirilebilir 2 tuşlu kontrol sistemini teknik verilerle tanımlar.

---

## 1. Rakip Analizi ve M5StickS3 Donanım Boşlukları (Bruce v1.17 Karşılaştırması)

### Mevcut Bruce v1.17 Envanteri (`src/modules/`)
Bruce halihazırda güçlü bir temel sunuyor:
- **WiFi:** Deauth/Beacon/Probe saldırıları (`wifi_atks.cpp`, `deauther.cpp`), `evil_portal.cpp`, `karma_attack.cpp`, `netcut.cpp`, `responder.cpp`, `sniffer.cpp`, `channel_analyzer.cpp`, `jam_detect.cpp`, `wifite.cpp`, `wifi_recover.cpp`, `pwnagotchi/`.
- **BLE:** `BLE_Suite.cpp` (FastPair, Samsung, GATT), `ble_sniffer.cpp`, `ble_spam.cpp`, `ble_ninebot.cpp`, `HFP_Exploit.cpp`.
- **Sub-GHz / nRF24:** `rf_scan.cpp`, `rf_protopirate.cpp` (50+ protokol, TPMS, araç kumandaları), `record.cpp`, `rf_spectrum.cpp`, `rf_waterfall.cpp`, `rf_bruteforce.cpp`, `rf_jammer.cpp`, `nrf_spectrum.cpp`, `nrf_mousejack.cpp`, `nrf_jammer.cpp`.
- **IR / RFID / Wire / USB / Ses:** `TV-B-Gone.cpp`, `custom_ir.cpp`, `ir_read.cpp`, `tag_o_matic.cpp`, `emv_reader.cpp`, `rfid125.cpp`, `PN532KillerTools.cpp`, `logic_analyzer.cpp`, `jtag_scan.cpp`, `ducky_typer.cpp` (`tr_TR` dahil), `massStorage.cpp`, `u2f.cpp`, `mic.cpp` (FFT + WAV kayıt), `esp_connection.cpp` (bire bir ESP-NOW dosya/komut paylaşımı).

Ancak Flipper Zero (Official, Momentum, Unleashed), ESP32 Marauder, GhostESP, Evil-M5Project, CatHack ve CapibaraZero ile kıyaslandığında **M5StickS3'ün yerleşik donanımının büyük kısmı şu an boş duruyor**.

### Faz-2 Yüksek Değerli Yeni Özellik Matrisi

| Donanım / Alan | Mevcut Durum (Bruce v1.17) | Faz-2 Hedef Özellikler (Rakip Esinlenmesi) | StickS3 Avantajı / Teknik Not |
| :--- | :--- | :--- | :--- |
| **`BMI270` 6-Eksen IMU** | `src/` içinde **sıfır** kullanım | 1. **Tek El Hareket Kontrolü:** Bilek eğimi ile kaydırma, sallama ile geri/sıfırlama, otomatik ekran dönüşü (`1 <-> 3`)<br>2. **USB/BLE Air-Mouse & Presenter:** Jiroskop kontrollü fare (`USBHIDMouse` + BLE HID)<br>3. **Cep/Çanta Hareket Alarmı:** Hırsızlık/dokunma sensörü (`1W` siren + RGB + ESP-NOW uyarı)<br>4. **Araçlar:** Dijital su terazisi, sallayarak MAC rastgeleleştirme, IMU entropi üreteci | `M5Unified` içinde `BMI270 INT1 -> M5PM1 GPIO4` hareket uyandırma hattı hazır tanımlı |
| **`ES8311` + MEMS Mic + 1W Hoparlör** | Sadece basit FFT spektrum ve WAV kayıt | 1. **Kalibre dBA/SPL Ses Ölçer + VOX:** Sese duyarlı gizli kayıt başlatıcı<br>2. **DTMF Encoder/Decoder:** Goertzel algoritması ile telefon/telsiz tonu çözme ve hoparlörden üretme<br>3. **Ultrasonik (18–24 kHz) Dedektör & Süpürücü:** Gizli ultrasonik takip beaconlarını yakalama<br>4. **Akustik FSK Modem & ESP-NOW Walkie-Talkie:** Kısa metinleri sesle aktarma ve bas-konuş ADPCM telsiz | `mic.cpp` 48 kHz örneklemeyle (24 kHz Nyquist) donanımsal olarak hazır |
| **USB-C OTG (`ESP32-S3`)** | `USBSerial`, `USBHIDKeyboard`, `USBMSC`, `U2F` | 1. **Canlı Wireshark PCAP Akışı (GhostESP/Marauder):** SD'ye yazmadan USB-CDC üzerinden canlı paket akışı<br>2. **USB-NCM / RNDIS Sanal Ağ Kartı + Responder:** Kilitli/açık PC'den USB Ethernet taklidi ile NTLMv2/DNS yakalama<br>3. **Kompozit USB (MSC + HID):** Aynı anda flash bellek + BadUSB enjeksiyonu | `ESP32-S3` tam hızlı USB-OTG donanımı + 8 MB PSRAM tampon |
| **ESP-NOW Mesh / Squad** | Yalnızca bire bir dosya/komut (`esp_connection.cpp`) | **GhostLink Tarzı Çoklu Düğüm Ağı:** Şifreli takım sohbeti, uzak StickS3 düğümlerinden senkron wardriving, koordineli IR/BLE/WiFi tetikleme | Wi-Fi AP/STA çakışması olmadan 2.4 GHz düşük gecikmeli yayın |
| **WiFi & BLE Açıkları** | Genel tarama, spam, pcap | 1. **AirTag / FindMy / SmartTag Takip Radarı (Marauder):** Anlık RSSI mesafe grafiği + sesli uyarı<br>2. **Cihaz Üstünde `.pcap -> .hc22000` Dönüştürücü (GhostESP):** PC gerekmeden Hashcat formatı üretme<br>3. **Pasif WIDS Gözcüsü:** Yakındaki deauth, Evil Twin veya BLE spam saldırılarına alarm<br>4. **FindMy Flipper Taklidi (Momentum):** Özel Apple/Google tracker yayını | 8 MB PSRAM içinde büyük PCAP/hash tamponlama mümkün |
| **Sub-GHz (CC1101) & nRF24** | Sabit frekans tarama, spektrum, temel MouseJack | 1. **Flipper Tipi Geniş Bant Frequency Analyzer HUD:** 300–928 MHz arası en güçlü piki anında kilitleme + tek tıkla yakalama<br>2. **`.sub` Çalma Listeleri ve Çok Tuşlu Uzaktan Kumanda UI (Momentum)**<br>3. **OOK Hava/Sensör Çözücü (`rtl_433`-lite):** 433/868 MHz sıcaklık, kapı zili, TPMS canlı paneli<br>4. **Birleşik 2.4 GHz Keşif + MouseJack PCAP Kaydı** | *Donanım sınırı:* Tek CC1101 aynı anda hem TX jam hem RX yakalama (RollJam) yapamaz; sadece harici ikinci verici ile mümkündür |
| **IR & RFID/NFC & Yaşam Kalitesi** | Özel IR, TV-B-Gone, temel PN532 | 1. **Flipper `.ir` Dosya Formatı ve Evrensel Kumanda Izgarası (Momentum):** TV, klima, projektör, fan paketleri<br>2. **Otel TV / Klima IR Brute-Force Süpürücüsü**<br>3. **PN532 Mifare Classic Sözlük + Mfkey32 + Manuel UID/ATQA/SAK Editörü**<br>4. **Protokoller Arası "Brucegotchi" XP & Seviye Sistemi (CatHack/Flipper Dolphin)** | `custom_ir.cpp` mevcut notunda Flipper `.ir` eksikliği açıkça belirtilmiş |

---

## 2. Flipper Kalitesinde Arayüz: Aseprite vs Prosedürel Grafik ve 60 FPS Mimarisi

### Mevcut Darboğazlar (Kod İncelemesi)
1. `boards/m5stack-sticks3/m5stack-sticks3.ini` içinde `USE_CANVAS` kapalıdır; `lib/DisplayDrivers/src/backends/m5gfx_hal.h:26` içinde `M5Canvas _canvas` tanımlı olmasına rağmen kullanılmaz.
2. `display.cpp` (`drawMainBorder`, `drawOptions`, `drawSubmenu`, `MainMenu::drawGridCell`) tüm dikdörtgen ve metinleri doğrudan SPI üzerinden ekrana basar; kaydırma sırasında sil-yeniden-çiz titremesi (flicker) oluşur.
3. `m5gfx_hal.cpp:159-170` içindeki 8-bit `pushImage` döngüsü piksel piksel `drawPixel()` çağırır. `display.cpp:2345-2351` içindeki `drawPngBin()` ise tek bir ikon için 240 ayrı SPI satır işlemi yapar.
4. `M5GFX` otomatik algılaması StickS3 panelini `SPI3_HOST` üzerinde **`40 MHz`** (`bus_freq_write = 40000000`) ile sürer (`esp32s3_board_data.hpp:1026-1030`), ancak asenkron DMA ve kirli-alan (dirty-rect) birleştirme kullanılmadığı için gerçek akıcılık düşer.

### Bellek ve Bant Genişliği Hesabı (`135×240`)
- **Tam Ekran RGB565 Çerçeve Tamponu:** `135 × 240 × 2 bayt = 64,800 B (~63.3 KiB)`.
  - StickS3'teki **8 MB Octal PSRAM**'in yalnızca **%0.77**'sidir (çift tamponlama bile `126.6 KiB`, yani %1.54). Dahili DIRAM'e dokunulmadığı için Wi-Fi ve BLE DMA tamponları etkilenmez.
- **40 MHz SPI Aktarım Süresi:** Efektif ~3.8–4.2 MB/s veri hızında tam ekran `64.8 KB` DMA transferi **`~15.5–17.0 ms`** sürer (yaklaşık 58–64 FPS tavanı). Sadece değişen alanın (`135×48` seçili satır = `12.96 KB`) basılması **`~3.2 ms`** sürer.

### Aseprite Sprite vs Prosedürel `M5GFX` vs Hibrit Karşılaştırma

| Yöntem | Flash Maliyeti (20 ikon + maskot + splash) | Çalışma RAM'i | Tema Rengi Uyumu | Sonuç |
| :--- | :--- | :--- | :--- | :--- |
| **Saf Prosedürel (`M5GFX`)** | ~2–4 KiB kod | 0 B | %100 dinamik | Çizgiler keskin ama karmaşık ikon ve maskotlarda görsel derinlik zayıf |
| **Aseprite 16-bit RGB565** | `48×48` = 4,608 B (~92 KiB); splash `135×240` = 64.8 KiB | RAM önbellekte yüksek | Sabit renkli (tema değişince renklenmez) | Zengin ama Flash/LittleFS tüketimi ağır |
| **Aseprite 1-bit XBM (`drawXBitmap`)** | `16×16` = 32 B; `32×32` = 128 B; `48×48` = 288 B (**toplam ~2.6–5.8 KiB**) | ~0 B (`.rodata`) | **%100 dinamik** (`priColor`/`bgColor`) | Flipper Zero estetiği: sıfır gecikme, jilet gibi piksel sanatı |
| **Aseprite 4-bit İndeksli (16 renk)** | `32×32` = 512 B; `48×48` = 1,152 B (**toplam ~14.8 KiB**) | 32 B palet LUT | 16 renkli palet üzerinden dinamik | Gölgelendirme, şeffaflık ve animasyonlu maskotlar için ideal |
| **Önerilen: Hibrit + PSRAM Canvas** | **~18–22 KiB Flash** | **63.3 KiB PSRAM** (`M5Canvas`) | **%100 dinamik** | **En iyi çözüm:** İkon/maskotlar Aseprite XBM/4bpp, çerçeve/animasyon/şelale prosedürel `M5GFX`, tek DMA aktarımı |

### Faz-2 UI Motoru Mimari Kararları
1. **PSRAM `M5Canvas` + Async DMA:** `m5gfx_hal` içinde `135×240` 16-bit tek PSRAM sprite açılır; her karede `canvas` üzerine çizilip sadece değişen dikdörtgen (dirty rect) `waitDMA()` + `pushImageDMA()` ile gönderilir.
2. **Aseprite Varlık Hattı:** `16×16` durum/liste ikonları ve `32×32` grid ikonları **1-bit XBM**; `48×48` ana menü/Brucegotchi maskot animasyonları **4-bit indeksli** C header atlası olarak `.rodata` içine derlenir.
3. **Hazır Tema Paketleri ve RAM Önbellek:** LittleFS/SD `.json` temaları menü gezintisinde satır satır dosyadan okunmaz; tema yüklendiğinde bir defada PSRAM'e (`<250 KiB`) alınır. Dahili 5 hazır tema (*Flipper Orange*, *Cyber Cyan*, *Matrix Green*, *Crimson Red*, *Monochrome OLED*) sıfır dosya bağımlılığıyla gelir.

---

## 3. Tam Türkçe (`TR`) Yerelleştirme ve Font Mimarisi

### Mevcut Sorunlar
- `m5gfx_hal.cpp:194-202` `textWidth()` fonksiyonu `s.length() * 6 * _textSize` döndürür; Türkçe `"Ş"`, `"ğ"`, `"İ"` gibi 2 baytlık UTF-8 karakterlerde genişliği yanlış hesaplayıp ortalama/kaydırma düzenini bozar.
- `m5gfx_hal.cpp:231` içindeki `setTextFont()` boştur, `display.cpp` ise sadece 6×8 ASCII GLCD font kullanır.
- `display.cpp` içindeki `wrapText()` ve `substring()` çağrıları UTF-8 karakter sınırlarını gözetmez.
- `mykeyboard.cpp` sadece `QWERTY`, `AZERTY` ve `QWERTZ` düzenlerini içerir (`ducky_typer.cpp:295` ise BadUSB için `KeyboardLayout_tr_TR` desteğine zaten sahiptir).

### Flash Maliyeti Karşılaştırması ve Çözüm
- **M5GFX dahili `efont` (`lgfx_efont_ja/cn/kr/tw`):** Kaynak dosyaları 17–33 MB, derlenmiş hali yüzlerce KB olduğu için uygun değildir (tamamı CJK glifleriyle doludur).
- **Önerilen: Özel Türkçe `u8g2` / `BDFfont` Alt Kümesi:**
  - Kapsam: ASCII `0x20–0x7E` (95 glif) + Türkçe harfler `Ç Ğ İ Ö Ş Ü ç ğ ı ö ş ü` (12 glif) + temel arayüz sembolleri (~112 glif).
  - Boyut: `6×10` ve `8×14` tek bitlik sıkıştırılmış bitmap font olarak Flash `.rodata` içinde boyut başına **~2.2–3.8 KiB**, iki boyut toplamı **~6 KiB**!
  - Alternatif yumuşatmalı (anti-aliased) `VLW` alt kümesi aynı 112 glif için ~12–18 KiB/boyut harcar.
- **Sıfır Heap `i18n` Katmanı (`src/core/i18n.h`):**
  - `enum StrId : uint16_t` ve Flash'ta duran `const char* const LANG_EN[]` / `LANG_TR[]` dizileri (`tr(STR_WIFI_SCAN)`). Dinamik `String` tahsisi sıfırdır.
  - `bruce.conf` içinde `"uiLang": "tr"` veya `"en"` saklanır.
  - `m5gfx_hal::textWidth()` doğrudan `M5_DRV.textWidth(s)`'e bağlanır ve `utf8Truncate()` / `utf8Wrap()` yardımcıları eklenir.
  - Sanal klavyeye **`TR_Q`** (Türkçe Q) ve **`TR_F`** (Türkçe F) dizilimleri eklenir.

---

## 4. Özelleştirilebilir 2 Tuşlu Kontrol Sistemi (`SEL` + `DW`)

### Mevcut Kısıtlar (`src/hal/inputs/buttons.cpp:49-100`)
1. `hal_buttons_poll_2()` her iki tuşta da `DoubleClick` dinleyicisi bağladığı için, tek basışta bile `ESP32_Button` çift tık zaman aşımını (`~250 ms`) bekler. Bu durum menülerde yapay bir gecikme hissi yaratır.
2. İki tuşa aynı anda basma (chord: `SEL + DW`) desteği yoktur.
3. Ön yüzdeki `SEL` tuşu varsayılan olarak `Next` (aşağı in), `DW` ise `Prev` (yukarı çık) yapar; bu durum fiziksel etiketiyle çelişir.

### Faz-2 Tuş Eşleme Mimarisi
- **Fiziksel Olaylar:** `SEL_SHORT`, `SEL_DOUBLE`, `SEL_LONG`, `DW_SHORT`, `DW_DOUBLE`, `DW_LONG`, `CHORD_SHORT` (`SEL+DW`), `CHORD_LONG` ve isteğe bağlı `IMU_TILT_UP`, `IMU_TILT_DOWN`, `IMU_SHAKE`.
- **Mantıksal Eylemler:** `ACT_NONE`, `ACT_NEXT`, `ACT_PREV`, `ACT_SEL`, `ACT_ESC`, `ACT_PAGE_NEXT`, `ACT_PAGE_PREV`, `ACT_QUICK_MENU`, `ACT_SCREEN_LOCK`, `ACT_SCREENSHOT`.
- **Sıfır Gecikme Modu:** Aktif profilde bir tuşun `*_DOUBLE` yuvası `ACT_NONE` ise `ESP32_Button` çift tık bekleme penceresi devre dışı bırakılır; kısa basış parmağı kaldırdığın an (`~20 ms` debounce ile) işlenir.

### `bruce.conf` İçinde Saklanan 3 Hazır Profil + Özel Atama

```json
{
  "keyProfile": "flipper",
  "keyMap": {
    "selShort": "sel",
    "selLong": "quick_menu",
    "dwShort": "next",
    "dwDouble": "prev",
    "dwLong": "esc",
    "chordShort": "lock_or_shot"
  }
}
```

1. **`Flipper-Style` (Varsayılan Öneri):** `SEL` kısa = **Seç** (anında tepki), `SEL` uzun = **Hızlı Menü / Bağlam**; `DW` kısa = **Sonraki**, `DW` çift = **Önceki** (veya açık ise IMU bilek eğimi), `DW` uzun = **Geri/Çıkış**; `SEL+DW` = **Ekran Kilidi / Ekran Görüntüsü**.
2. **`StickS3-Instant` (Çift Tıksız, 0 ms Gecikme):** `SEL` kısa = **Sonraki**, `SEL` uzun = **Seç**; `DW` kısa = **Önceki**, `DW` uzun = **Geri/Çıkış**; `SEL+DW` = **Hızlı Menü**. Çift tık beklemesi tamamen kapalı olduğu için en hızlı menü tepkisini verir.
3. **`Bruce-Classic`:** Mevcut stok davranış (`SEL` kısa = `Next`, çift/uzun = `Sel`; `DW` kısa = `Prev`, çift/uzun = `Esc`).

Uzun basışlarda PSRAM tuvalde akıcı bir ilerleme halkası çizilir; `ES8311` üzerinden hafif tıklama sesi (isteğe bağlı) geri bildirim verir.
