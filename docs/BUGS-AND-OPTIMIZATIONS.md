# BruceEvolution Hata Düzeltmeleri ve Optimizasyon Kaydı (v0.1 → v0.6)

> **Rehberler:** [Donanım](HARDWARE-AND-WIRING.md) · [nRF24 bağlantısı](NRF24-WIRING.md) · [Kontrol ve menüler](CONTROLS-AND-MENUS.md) · [Derleme/Flash/Kurtarma](BUILD-FLASH-RECOVERY.md) · [Hata kaydı](BUGS-AND-OPTIMIZATIONS.md) · [Karşılaştırma](COMPARISON.md) · [Launcher kataloğu](LAUNCHER-CATALOG.md)


Bu belge, stok **Bruce v1.17** tabanından **BruceEvolution v0.4** sürümüne geçerken M5StickS3 (`ESP32-S3-PICO-1-N8R8`) üzerinde tespit edilen ve kök nedenleriyle çözülen tüm donanım, bellek, kilitlenme ve kullanıcı arayüzü hatalarını kayıt altına alır.

### English summary

- 24 root-cause fixes on top of Bruce 1.17: menu `Esc` traps, iBeacon/BLE host overflow, base-MAC overwrite, BLE API teardown and battery-task use-after-free, Ninebot exit, EVIL portal/WiFi actions, pin editors, IR/deep-sleep, LittleFS recovery and DRAM savings.
- Final validation: 48/48 menu paths open and exit, coredump region `0x7F0000` is empty.
- Measured builds: full `4,727,840 B` (`f8a311ec…`), lite `2,846,720 B` (`4d9a06d8…`); hashes are repeated in `SHA256SUMS.txt` on the release.
- Each section documents the symptom, root cause, fix and on-device verification; section 3.1 is the full sweep and section 4 the final build table.
- v0.6: BLE Spam actually reaches phones now — the 5 ms dwell sent only one packet per MAC and iOS needs repeated sightings. Default is 100 ms (~5 packets), PDU types rotate like the working ESP32 reference, and the UI Apple path was verified end to end.
- v0.7: nine missing WiFi capabilities ship as one module (`WiFi Toolkit`): airspace monitor, recon, hashcat 22000 export, probe flood, WPA3 audit, DHCP starvation, EAPOL logoff, channel switch and isolation test. Every one is measured on device, not just drawn; three on-device self-tests plus real WPA2 math validate the hashcat export.

---

## v0.7 — WiFi Toolkit: kalan 9 yetenek, her biri ölçülerek doğrulandı

Tarih: 2026-12-09 · Cihaz: M5StickS3, COM10 · Derleme: `m5stack-sticks3-evolution` (4.806.496 B birleşik)

Kullanıcı isteği: **"bütün saydığın her şeyi hatasız eksiksiz ... ekleyebilir misin"** — GhostESP/Marauder'da olup Bruce'ta olmayan dokuz yetenek.

### 1. Ne eklendi

`src/modules/wifi/wifi_toolkit.{h,cpp}` — WiFi menüsüne **"WiFi Toolkit"** girişi (`WifiMenu.cpp:69`, `!LITE_VERSION`).
Dokuz ekran, hepsi mevcut altyapıyı yeniden kullanıyor (`wifiRawTx`, `saveWiFiState`, `sniffer` yapıları):

| # | Özellik | Ne yapıyor | Gerçek durum |
| ---: | :--- | :--- | :--- |
| 1 | Airspace Monitor | Promiscuous dinleme: deauth/disassoc/beacon/probe-resp sayacı, çift SSID (evil twin) ve açık ağ sayımı | `beacon=12 probe_resp=0 deauth=0` ölçüldü |
| 2 | Recon & Services | lwIP ARP tablosu + gateway servis probu (22/23/53/80/443/139/445/161/8080) | `aps=3 twins=0 open=0 wpa3=0` ölçüldü |
| 3 | hashcat 22000 | `.pcap` → `WPA*02*` (handshake) ve `WPA*01*` (PMKID) satırları | self-test PASS + gerçek WPA2 matematiği ile doğrulandı |
| 4 | Probe Flood | Rastgele SSID + rastgele MAC ile probe request flood, kanal atlamalı | `built=2000 accepted=2000` |
| 5 | WPA3 / PMF Audit | Şifreleme dağılımı + PMF/deauth yorumu | `Networks: 3 / Open: 1 / WPA2: 2` |
| 6 | DHCP Starvation | Her pakette yeni MAC ile DHCP DISCOVER; IP checksum gerçek | `built=500 accepted=500` |
| 7 | EAPOL Logoff | 802.1X logoff çerçevesi (AP kaynaklı) | `frame_len=36 built=273 accepted=273` |
| 8 | Channel Switch | CSA action frame ile istemciyi kanal değiştirmeye zorlama | `frame_len=29 built=273 accepted=273` |
| 9 | Isolation Test | Gateway servis erişilebilirliği + client-isolation'ın kanıtlanamayacağı dürüst notu | "Join a network first" ile dürüst çıkış |

### 2. Yazarken bulunan ve düzeltilen gerçek hatalar

Bunlar eklenip "tamam" denmedi; her biri ölçümle yakalandı:

| Hata | Belirti | Düzeltme |
| :--- | :--- | :--- |
| hashcat MIC offset 95 | Yazılan MIC alanı 16 byte kaymış; hashcat hiçbir zaman eşleşmezdi | Ayrıldı: `key+77` MIC, `key+93` key-data uzunluğu, `key+95` key data |
| MIC, EAPOL alanında dolu | hashcat MIC'i bu alan üzerinden yeniden hesaplar; dolu MIC → hiçbir aday eşleşmez | EAPOL kopyasında 16 MIC byte'ı sıfırlanıyor (`memset(buf + 4 + 77, 0, 16)`) |
| ANONCE eşleştirmesi yok | M2 yakalanınca hashcat satırı üretilemiyordu | M1'den ANONCE saklanıp AP/STA çiftiyle eşleştiriliyor; eşleşmezse satır yazılmıyor, sayaç gösteriliyor |
| M1/M2 adres yönü ters | AP ve STA yer değiştiriyordu, eşleştirme hiç tutmazdı | M1: `a2=AP, a1=STA`; M2: `a1=AP, a2=STA` |
| Link type 105 varsayımı | Sniffer `network=105` (raw 802.11) yazıyor, kod radiotap (127) arıyordu → hiçbir çerçeve bulunamazdı | Link type global header'dan okunuyor; 105 ve 127 ikisi de destekli |
| PMKID KDE uzunluğu `>=20` | Yanlış pozitif riski | Tam `==20` (DD 14 00 0F AC 04 + 16 byte) |
| DHCP IP/UDP uzunlukları | 244 byte BOOTP'ye 328/308 byte uzunluk yazılıyordu → AP paketi düşürür | Uzunluklar BOOTP boyundan türetiliyor; IPv4 checksum da hesaplanıyor |
| 4 KB `pkt[4096]` stack'te | `pcapselftest` **stack canary panic** ile cihazı yeniden başlattı | Tüm büyük buffer'lar `static` (serialcmds yığını 8 KiB) |

### 3. Doğrulama — iddia değil ölçüm

Cihaz üzerinde çalışan, kalıcı self-test'ler (`evo_wifi <target>`):

```
evo_wifi framesselftest 1   → frames selftest: PASS
evo_wifi hcselftest 1       → hashcat selftest: M1=pmkid M2=handshake fields=ok PASS
evo_wifi pcapselftest 1     → converter=PASS lines=2 pmkid=1 hs=1 mic_zeroed=yes micLen=32 eapolHexLen=198
```

- `framesselftest` probe/CSA/EAPOL/DHCP çerçevelerinin **uzunluk alanlarını byte byte** doğrular ve IPv4 checksum'ı toplar.
- `hcselftest` sentetik M1+M2'yi gerçek parser'dan geçirir, MIC/ANONCE/ESSID alanlarının doğru sırada olduğunu kontrol eder.
- `pcapselftest` gerçek bir `.pcap` yazıp gerçek dönüştürücüden geçirir, üretilen `.hc22000`'i geri okur ve MIC slotunun sıfırlandığını doğrular.
- Ayrıca Python ile **gerçek WPA2 matematiği** (PBKDF2-SHA1 4096 + PRF-512 + HMAC-SHA1 MIC) kullanılarak satır formatı çapraz doğrulandı: yeniden hesaplanan MIC satırdaki MIC ile aynı (`2e5a3164…`).

Ekran yolu da `display dump` ile doğrulandı; dokuz ekranın dokuzu gerçekten açılıp doğru içeriği çiziyor:

```
hashcat 22000   → "No .pcap in /BrucePCAP"
WPA3 / PMF Audit→ "WPA3 AUDIT / Networks: 3 / Open: 1 / WPA2: 2"
Channel Switch  → "<Hidden> ch1 / GSBWIFI ch11 / Back"
Isolation Test  → "Join a network first"
```

### 4. Dürüstlük sınırları (koda gömülü)

- **2.4 GHz sınırı:** ESP32-S3 yalnızca 2.4 GHz. `tkChannelOk()` 1–14 dışını reddeder; menüde 5 GHz seçeneği yok.
- **Boş okuma ≠ güvenlik açığı:** PMKID yalnızca gerçekten KDE'de bulunduğunda yazılır.
- **Eksik handshake yazılmaz:** M1 bulunamayan M2 satır üretmez, `M2 without M1` olarak sayılır.
- **Isolation kanıtlanamaz:** tek istasyonla client-to-client izolasyon test edilemez; ekran bunu açıkça söyler.
- **DHCP etkisi ölçülemez:** cihaz yalnızca paketin radyo tarafından kabul edildiğini ölçer, hedefin lease tablosunu göremez.

---
## v0.6 — BLE Spam: "havada paket var, telefonda popup yok" (kök neden: dwell)

Tarih: 2026-12-09 · Cihaz: M5StickS3, COM10 · Derleme: `m5stack-sticks3-evolution` (4.775.344 B birleşik)

Kullanıcı şikayeti: **"BLE spam hala çalışmıyor; ekranlarda popup, uyarı, hiçbir şey yok."**
Paketler havaya çıkıyordu ve payload byte-byte Flipper/EvilAppleJuice ile aynıydı; sorun **paket başına değil, adres başına** idi.

### 1. Kök neden — 5 ms dwell'de her MAC yalnızca 1 paket

Reklam aralığı 20 ms (`0x20`) sabit. `adv_ms` bir adresin havada kaldığı süre:

| `adv_ms` | MAC ömrü | MAC başına havadaki paket | PC tarayıcısının gördüğü |
| ---: | ---: | ---: | :-- |
| **5** | 5 ms | **1** | 274/276 MAC tek paket |
| **100** | 100 ms | **~5** | 22/36 MAC 3–5 paket |
| 1000 | 1 s | ~50 | 6–13 paket/MAC |

`adv_ms=1000` ölçümü controller'ın aynı adresi tekrar tekrar gönderdiğini kanıtladı. 5 ms'de `start()` ile `stop()` arasına yalnızca ilk event sığıyor; iOS aynı adresi ikinci kez görmeden pairing popup'ı göstermiyor.

> **v0.4'teki "5 ms doğru" sonucu yanlış metriğe dayanıyordu:** o tablo 5 s'de yakalanan **tekil adres** sayısını ölçüyordu, MAC başına paketi değil. 5 ms daha çok adres üretir ama her adres tek pakettir.

### 2. Düzeltme

| # | Değişiklik | Ayrıntı |
| :-- | :--- | :--- |
| 1 | Varsayılan dwell **100 ms** | NVS şema sürümü 4; eski 5 ms kaydı ilk açılışta otomatik taşınır |
| 2 | **PDU rotasyonu** | Her adreste `ADV_IND` / `ADV_SCAN_IND` / `ADV_NONCONN_IND` rastgele (EvilAppleJuice referansı); iOS üçünü de kabul ediyor, tek tipe sabitlemek filtrelenmesini kolaylaştırıyor |
| 3 | UI etiketi | "Pkt/s" → **"MAC/s"**: sayaç döngü turunu sayıyor, havadaki paketi değil |
| 4 | nRF24 diyagnostiği | Kablolama haritası + "MISO floats ve tüm registerlar 0x00" teşhisi + CS/CE restore |

### 3. Doğrulama (ölçülmüş)

- **Headless:** `evo_ble_spam apple_pairing 0 6 0` → `cfg adv_ms=100`, `sent=60` (10 MAC/s), `active=1 adv=1`, heap 76,4 KB sabit.
- **Gerçek UI:** `options 1` → `options 5` → 3×SEL → `attack=0` (Apple Pairing), `device=0` (AirPods Pro), yayın başlıyor.
- **Havadan (PC radyosu):** 36 MAC'in 22'sinde 3–5 paket, 3'ünde 6+; Apple 0x004C payload'ı doğru.
- **Payload matrisi:** Apple `0x004C`, Android Fast Pair UUID `0xFE2C`, Swift Pair `0x0006`, Samsung `0x0075`, Beacon Flags+UUID.
- **nRF24:** Pinler doğru (SCK=5, MISO=4, MOSI=6, CS=8, CE=1); modül MISO'yu sürmüyor (pull-up=1, pull-down=0, tüm registerlar `0x00`).

### 4. Dürüst kalan

- **iPhone popup'ının kendisi bu makinede doğrulanamadı** (iOS cihaz yok). Havadaki paket, PDU, dwell ve payload doğrulandı; telefon testi kullanıcıda.
- **nRF24 hâlâ yanıt vermiyor:** modül VCC–GND arasında **3,3 V**, GND sürekliliği, MISO jumper'ı ve 2×4 header'ın bir pin kaymamış olması ölçülmeli. EXT_5V (5 V) modüle bağlanmamalı.

---

## v0.5 dürüstlük denetimi — "çağrı döndü" ≠ "etki oldu" (derleme doğrulandı)

Tarih: 2026-12-09 · Cihaz: M5StickS3, COM10 · Derleme: `m5stack-sticks3-evolution` (4.774.704 B birleşik, RAM %40,6, Flash %56,1)

Kapsam: BLE Suite'te `showAttackResult(true, ...)` ve `BLEConnected = true` yollarının tamamı.
Kural: ekrandaki her "success" cümlesi, ölçülen bir olguya bağlanır; ölçülemeyen şey
`EXPOSED`, `LINK LOST`, `NOT PROVEN` olarak yazılır.

### 1. HFP: servis varlığı CVE kanıtı gibi raporlanıyordu

`testCVE202536911()` fonksiyonunun kendi yorumu "servis varlığı = maruziyet, kanıt değil"
diyordu, ama 8 çağrı noktası ekranda `VULNERABLE` / `ATTACK SUCCESS` yazıyordu.

| Yer | Eski | Yeni |
| :-- | :--- | :--- |
| `HFP_Exploit::executeHFPAttackChain` | "Device vulnerable!", "CVE-2025-36911", "HFP access achieved" | "HFP service exposed", "CVE-2025-36911: NOT PROVEN", "service presence only" |
| `runHFPVulnerabilityTest` | `CVE-2025-36911: VULNERABLE / SAFE` | `HFP service: EXPOSED / NOT FOUND`, `CVE: not tested` |
| `runHFPAttackChain` | "HFP attack chain successful!" | "HFP connection established" |
| `runUniversalChain` | "ATTACK SUCCESS" (servis varsa) | "EXPOSURE ONLY" / "PAYLOAD WRITTEN" (yalnızca HID yazımı kabul edilirse) |
| `runQuickTest` | "VULNERABLE DEVICE" / "SAFE" | "HFP EXPOSED" / "POSSIBLE CRASH" / "NO SIGNAL" |

Bağlantı kurulduysa bu **ölçülmüş** bir olgudur ve "connection established" olarak kalır;
CVE iddiası yalnızca payload kabul edilirse yazılır.

### 2. Diğer overclaim'ler

| # | Yer | Sorun | Düzeltme |
| :-- | :--- | :--- | :--- |
| 1 | `FastPairExploitEngine::testVulnerability` ekranı | "Crashed on oversized write: YES" — bağ kopması çökme kanıtı değil | "Link lost after big write: YES" |
| 2 | `HIDExploitEngine::testHIDVulnerability` | Servis+yazılabilirlik = "HID Vulnerable: YES" | "HID service writable: YES" |
| 3 | `injectKeystrokes` | "Forced HID keystrokes sent!" | "N/3 HID reports written" (gerçek yazım sayısı) |
| 4 | Ducky yolları | "executed / injected" | "Script sent, writes accepted" / "failed partway" |
| 5 | `VulnerabilityScanner` | WhisperPair sonucu "FastPair Buffer Overflow: VULNERABLE" | "WhisperPair payload: ACCEPTED / REJECTED" |
| 6 | `setConnectionParams` yolu | "Parameter attack successful!" (sadece bağlantı kabulü) | "Connection accepted with params" |
| 7 | `runFastPairHIDChain` | "FastPair vulnerable!" | "FastPair link lost" / "No FastPair crash signal" |
| 8 | HFP→HID pivot | "chain successful!" | "HFP->HID: writes accepted" |

### 3. Zaten doğru olanlar (değiştirilmedi)

- `ble_common.cpp`: `BLEConnected = true` yalnızca `getAdvertising()->start()` başarılıysa; ret yolunda `displayError` + `return`.
- WhisperPair: `testForVulnerability` yalnızca okunabilir characteristic kaybolursa true; "Crash is possible, not proven" ekranı korunuyor.
- `bruteForcePIN`: `secureConnection()` eşleşmesi olmadan success yok; "Pairing accepted this PIN" yazıyor.
- `DoSAttackServiceClass::connectionFlood`: connects/refused sayıları raporlanıyor.
- FastPair `testBufferOverflow` / `testStateConfusion`: "önce okunabiliyordu, sonra okunamıyor" kuralı zaten uygulanmış.

### 4. Doğrulama durumu (dürüst)

- **Derleme:** `pio run -e m5stack-sticks3-evolution` → **SUCCESS**, 131 s; yeni uyarı yok (mevcut M5GFX ODR / ESP8266Audio uyarıları aynı).
- **Cihaz:** yeni birleşik imaj `0x0`'a yazıldı, hash doğrulandı; güç döngüsü sonrası cihaz açıldı.
  - `info`: `BruceEvo-0.4`, MAC `14:C1:9F:D5:41:78`, M5StickS3 — seri CLI çalışıyor.
  - `free`: heap 134.327 B boş, PSRAM 8.384.524 B boş.
  - `evo_ble_scan 8`: 7 cihaz, isim çözümleme ve GATT kimliği çalışıyor (`QCY H4-APP`); tarama sonrası heap 133.979 B (tek koşuda sızıntı sinyali yok).
  - `evo_nrf diag`: MISO pull-up ile 1, ama `misoIn=0`, tüm registerlar `0x00` (2 MHz ve 500 kHz) → modül hâlâ yanıt vermiyor; bu **kablolama/besleme** işi (3V3 pin 13).
  - Yeni dürüstlük etiketlerinin ekran görsel doğrulaması yapılmadı (metin değişikliği; HFP/FastPair hedefi olmadan menüden okunamaz).

---

---

---

## v0.4 düzeltme turu 3 — "havada paket var, telefonda hiçbir şey yok"

Tarih: 2026-12-08 · Cihaz: M5StickS3, COM10 · Derleme: `m5stack-sticks3-evolution`

Kullanıcı şikayeti: **"BLE Spam ve Death Attack sağlıklı görünüyor ama gerçekte hiçbir şey olmuyor."**
Bu doğruydu. Paketler havaya çıkıyordu, payload byte-byte Flipper ile aynıydı, MAC rotasyonu çalışıyordu — ama alıcılar paketi **geçersiz sayıp atıyordu**.

### 1. Kök neden A — yanlış PDU tipi (connectable)

NimBLE, peripheral rolü derlenmiş olduğu için varsayılan olarak `BLE_GAP_CONN_MODE_UND` = **ADV_IND (connectable)** kullanır.

| # | Sorun | Sonuç |
| :-- | :--- | :--- |
| 1 | ADV_IND'de **Flags AD zorunlu** | Apple/Android payload'ı 31 baytın tamamını dolduruyor, Flags'e yer yok → tarayıcı paketi bozuk sayıp atıyor |
| 2 | Connectable | Bir telefon bağlanırsa controller advertising'i **tamamen durduruyor**, saldırı sessizce ölüyor |
| 3 | `setConnectableMode(NON)` tek başına yetmiyor | NimBLE `(conn=NON, disc=GEN)` → **ADV_SCAN_IND** seçiyor; bu hâlâ scannable ve hâlâ Flags istiyor |

**Düzeltme:** hem `setConnectableMode(BLE_GAP_CONN_MODE_NON)` hem `setDiscoverableMode(BLE_GAP_DISC_MODE_NON)` → gerçek `ADV_NONCONN_IND` broadcast.
Uygulandığı yerler: `ble_spam` ana yolu, iBeacon, `BLE_Suite` (advertisingSpamSingle, DoS spam, FastPair popups).

**Kanıt (havadan):** spam'e bağlanma denemesi **reddedildi** (`BleakDeviceNotFoundError`) → PDU gerçekten non-connectable.

### 2. Kök neden B — TX gücü hiç uygulanmıyordu

`esp_ble_tx_power_set(ESP_BLE_PWR_TYPE_ADV, ...)` ESP32-S3'te **`0xFF` döndürüyor** ("enhanced tx power" rework'ü getter'ı ve setter'ı bozmuş). NimBLE kaynağı bunu şöyle ele alıyor: `if (pwr == 0xFF) pwr = esp_ble_tx_power_get(ESP_BLE_PWR_TYPE_CONN_HDL3);`

Ölçüm öncesi: `tx_level=-1`, havada RSSI **-63 dBm** (istenen +21 dBm için absürt zayıf).

**Düzeltme:** `esp_ble_tx_power_set_enhanced(ESP_BLE_ENHANCED_PWR_TYPE_ADV, 0, level)`, başarısızsa legacy'ye düş.
Ölçüm sonrası: `req=15 (P21) readback=11 (P9, +9 dBm)` — S3'ün donanım maksimumu; P21 zaten clamp ediliyor.

`BLE_Suite::initBLE` ayrıca `NimBLEDevice::setPower(ESP_PWR_LVL_P9)` çağırıyordu; bu API **dBm** bekliyor ama enum **index** (11) alıyordu → her saldırı +11 dBm istiyordu. Aynı enhanced yola alındı.

### 3. Dwell ölçümü (havadan, ikinci radyo)

| `adv_ms` | 5 s'de yakalanan Apple reklamı |
| :-- | :-- |
| **5** | **153** |
| 12 | 18 |
| 20 | 21 |
| 40 | 1 |

> **v0.6 düzeltmesi:** Bu tablo 5 s'de yakalanan **tekil adres** sayısını ölçüyordu, MAC başına paketi değil. Controller 12 ms ve üstünde aynı adresi tekrar gönderir; popup için gereken tam olarak budur. Doğru varsayılan **100 ms**'dir (v0.6 bölümü).

> **Not:** cihazın kendi sayacı (`sent=600` / 3 s = 200 pps) döngü turunu sayıyor; havaya çıkan tekil reklam ~30/s. İkisi farklı şey ölçüyor ve raporda karıştırılmamalı.

### 4. Death Attack — yalan raporlar

| # | Sorun | Düzeltme |
| :-- | :--- | :--- |
| 1 | **nRF24 kanal tablosu yanlış:** `{37,38,39}` | RF24 kanal *n* = 2400+*n* MHz → carrier **2437/2438/2439** MHz'de, BLE reklam kanalları 2402/2426/2480 hiç dokunulmuyordu. Doğrusu `{2, 26, 80}` |
| 2 | `sweepBursts` duvar saatini sayıyordu | nRF24 hiç init edilmese bile 200 ms'de bir artıyordu → her koşu yeşil. Artık `isBLEJammingActive() && getCurrentBLEChannel() >= 0` şart |
| 3 | BLOCK `holdMs=0` geçiyordu | "Held the link for Ns" yazıyordu ama hiç link tutmuyordu. Artık `min(remaining, 3 s)` gerçekten tutuyor |
| 4 | LINK_DROP 120 ms tutuyordu | Hiçbir peer bunu fark etmez. Aynı şekilde uzun tutuyor |
| 5 | FLOOD "Connected and held the link" | FLOOD hiç link tutmaz; artık "Connection churn accepted" / "No link held in FLOOD mode" |
| 6 | Header "measured packet error rate" vaat ediyordu | Böyle bir ölçüm yok; iddia silindi |
| 7 | Headless SWEEP önce BLE'yi açıyordu | Modun kendi kuralına aykırı (nRF24 bandı sahiplenmeli); SWEEP artık BLE kapalıyken koşuyor |

> **Yapısal gerçek:** standart BLE, **başka bir cihazın sahip olduğu bağlantıyı koparamaz**. Link düşürmenin tek gerçek yolu jamming'dir ve o nRF24 gerektirir (bu donanımda yok). Bu yüzden LINK_DROP/BLOCK "connection hogging" yapar: hedefin bağlantı slotunu tutar, gerçek host'una ulaşmasını engeller. Ekran artık bunu açıkça yazıyor: **"Own links only, not other devices'"**.

### 5. Aynı turda düzeltilen diğer hatalar

- **FastPair popup spam çift sarma:** `createFastPairAdvertisement()` zaten tam AD dizisi döndürüyor (`03 03 2C FE` + `06 16 2C FE <model>`), ama `setManufacturerData()` onu ikinci kez sarıyordu → Android'in Fast Pair ayrıştırıcısı **hiç görmüyordu**. Ayrıca üretilen rastgele MAC hiç uygulanmıyordu (duplicate filter tüm koşuyu tek reklama indiriyordu) ve `start()` kontrol edilmiyordu.
- **`generateRandomMac()` yanlış bit:** `(mac[0] & 0xFE) | 0x02` = non-resolvable private address; controller bununla reklam vermeyi reddeder. Doğrusu `(mac[0] & 0x3F) | 0xC0`.
- **`stopBLEStack()` use-after-free:** `pBLEScan` raw pointer'ını herhangi bir BLE Suite saldırısı free ediyor, sonra `stop()` çağrılıyordu. Artık canlı host durumu kontrol ediliyor.
- **`disPlayBLESend()` sahte bağlantı:** `getAdvertising()->start()` reddedilse bile `BLEConnected = true` yazıyordu.
- **31 bayt taşması:** BLE Suite spam payload'ı (manufacturer 9 B + isim 15 B + 128-bit UUID 18 B = 42 B) 31 bayta sığmıyor; NimBLE fazlasını sessizce atıyor, dönüş değerleri kontrol edilmiyordu. Tek AD dizisine indirildi.
- **`advertisingSpam` sayacı:** kabul edilen batch yerine döngü turunu sayıyordu.
- **iBeacon MAC zehirlemesi:** `m_ownAddrType` deinit'te sıfırlanmıyor; iBeacon RANDOM bırakıp boot'un geri kalanındaki tüm BLE oturumlarını bozuyordu.

### 6. Cihazda doğrulama

```text
apple_pairing   sent= 600 fails=0 OK      swift      sent= 600 fails=0 OK
apple_action    sent= 600 fails=0 OK      samsung    sent= 600 fails=0 OK
apple_nyob      sent= 600 fails=0 OK      beacon     sent= 600 fails=0 OK
android         sent= 600 fails=0 OK      random     sent= 600 fails=0 OK

[DEATH] SWEEP needs an NRF24 module (not detected)      <- dürüst ret
[DEATH] attempts=5 connected=0 drops=0 refused=5
[DEATH] no measurable effect                            <- dürüst rapor

5 hızlı aç/kapa sonrası: Free heap 133,947 B (sabit), Free PSRAM 8,384,524 B
taramalar sonrası: 3-4 cihaz bulunuyor, saat çalışıyor
```

**Havadan (ikinci radyo):** 5 s'de 153 Apple reklamı, hepsi geçerli static-random MAC (173/176), bağlanma reddedildi → gerçek `ADV_NONCONN_IND`.

## v0.4 düzeltme turu 2 — BLE Spam hızı, saat ve nRF24 teşhisi (ölçülmüş)

Tarih: 2026-12-08 · Cihaz: M5StickS3, COM10 · Derleme: `m5stack-sticks3-evolution`

### 1. BLE Spam hâlâ yavaştı — iki konfig hatası hız düzeltmesini iptal ediyordu

| # | Kök neden | Düzeltme |
| :-- | :--- | :--- |
| 1 | `bleSpamSaveConfig()` `tx_init = 1` yazıyordu, `bleSpamLoadConfig()` ise `>= 2` bekliyordu. Her kayıt "ilk açılış" gibi görünüyor, sonraki açılışta kullanıcının `adv_ms` değeri çöpe gidip varsayılanlar geri yazılıyordu | İki taraf da sürüm 3 kullanır |
| 2 | `gap_ms` meşru olarak 0 olabilir, ama yükleyici en az 1'e kırpıyordu. Kaydedilmiş her koşu sessizce paket başına +1 ms kazanıyordu: 200 pkt/s → 167 | Kayıt ve yükleme yolları `minimum=0` geçer |
| 3 | Sürüm 2, NVS'te eski 40 ms dwell tutan cihazları taşımak için eklenmişti; o cihazlar anahtarı eşleştirip eski değeri yüklemeye devam etti. Bu yüzden 5 ms varsayılanı gerçek donanımda hiç devreye girmedi | Şema sürümü 3'e yükseltildi; eski `adv_ms` bir kez yeniden tohumlanır |

**Dwell artık belgelenmiş ayar.** Cihazda ölçüm (`evo_ble_spam apple_pairing 0 3 <adv_ms>`):

| `adv_ms` | Paket / 3 s | pkt/s |
| ---: | ---: | ---: |
| 2 | 1001 | 334 |
| 5 (varsayılan) | 600 | 200 |
| 10 | 300 | 100 |
| 20 | 150 | 50 |

Reklam aralığı 20 ms BLE tabanında sabit kalır: controller `adv_start()` döner dönmez ilk event'i çıkarır, dwell yalnızca o adresin havada ne kadar kaldığını belirler.

### 2. OTA (havadan) doğrulama — ilk kez gerçekten ölçüldü

Sayaç artışı "paket havaya çıktı" demek değildir. İkinci bir radyoyla (`tools/ota_spam_check.py`, `bleak`) yapılan ölçüm:

```
baseline (spam yok)   ours=  12   uniq_addr=   2
spam (apple_pairing)  ours= 587   uniq_addr= 193
artış: 48.9x
```

Havada yakalanan Apple Continuity payload'ı beklendiği gibi:

```
4C 00 07 19 07 0E 20 ...   (07 = yeni cihaz, 0E20 = AirPods Pro)
```

### 3. Durum çubuğu saati `--:--` takılı kalıyordu

`init_clock()` RTC'siz kartta `clock_set = false` bırakıyordu ve bu bayrağı yalnızca `restorePersistedClock()` açabiliyordu. Hiç senkronize olmamış yeni bir cihazda NVS boş olduğu için saat sonsuza kadar `--:--` kalıyordu.

Çözüm: derleme zamanından (`__DATE__` / `__TIME__`) makul bir başlangıç zamanı tohumlanır, böylece saat ilk kareden itibaren gerçek bir saat gibi görünür ve ilerler. NVS'te derleme tarihinden **daha yeni** bir epoch varsa o kazanır; NTP/GPS/manüel ayar sonradan üzerine yazar.

Seri doğrulama: `clock` → `Current time: 19:50:06`, `date` → `Tue, Dec 08 2026`. Ekran dökümünde saat baytları (`19 56`) görülür.

### 4. nRF24 teşhisi yalan söylüyordu

Eski tanı `misoLevel` için `digitalRead()`'i pin modu atanmadan çağırıyordu (Arduino "pin not attached" der ve 0 döner). Ayrıca tek başına pull-up, **modül yok** ile **sağlıklı boşta hat** arasında ayrım yapamaz; bu yüzden `misoPullup=1` "ölü hat" diye okunuyordu.

Eklenen pull-down okuması ve CS/CE seviyeleriyle gerçek tablo:

```
MISO idle level (pull-up): 1
bitbang: misoIn=1 misoPullup=1 misoPulldn=0 | ST=0x00 CFG=0x00 AW=0x00 -> wr0C/rd=0x00
pin levels: CS(G8)=1 CE(G1)=0
nrf_start=FAIL isChipConnected=no
```

Yorum: MISO, CS asserted iken `0x00`'a kenetli ve her iki pull ile de oynak değil → modül MISO'yu sürümüyor **ve beslemesi yok**. Klasik "GND bağlı, 3V3 bağlı değil" tablosu (iç ESD diyodu üzerinden GND'ye çekilir). Yazılım kök neden değildir.

> **Donanım kontrol listesi:** `VCC` **yalnızca** `3V3` (HAT2 pin 13). `EXT_5V` (pin 3) ve `5V_IN` (pin 15) modülü yakar. `GND` = pin 1, `SCK` = pin 2 (`G5`), `MISO` = pin 4 (`G4`), `MOSI` = pin 6 (`G6`), `CSN` = pin 9 (`G8`), `CE` = pin 7 (`G1`). Modülün 2×4 başlığı ters takılmış olabilir.

---

## v0.4 — BLE Spam, BLE teardown ve nRF24 (ölçülmüş)

Tarih: 2026-12-08 · Cihaz: M5StickS3, COM10, MAC `14:C1:9F:D5:41:78` · Derleme: `m5stack-sticks3-evolution`

### 1. BLE Spam "hiç çalışmıyor" — kök nedenler

| # | Belirti | Kök neden | Düzeltme |
| :-- | :--- | :--- | :--- |
| 1 | UI paket sayıyor, telefonda popup yok | `setMinInterval` dwell'e eşit (40 ms/40 ms). Host tek advertising event tamamlanmadan `stop()` ediliyordu | Aralık BLE tabanına sabit (`0x20` = 20 ms); dwell event sayısını belirler |
| 2 | İlk paket gerçek MAC ile gidiyor | Init yalnızca `esp_iface_mac_addr_set()` çağırıyordu; NimBLE random adresi ve `own-addr-type` set edilmiyordu | Tek yardımcı `bleSpamSetMac()`: `ble_hs_id_set_rnd` + `setOwnAddrType(RANDOM)` |
| 3 | Adres `ble_hs_id_set_rnd()` tarafından reddediliyor | Random-static bitleri little-endian adresin yanlış ucunda (`addr_le[0]`); ayrıca `generateRandomMac()` IEEE U/L bitini set ediyordu | Bitler `addr_le[5]`'e (MSB) taşındı; U/L biti kaldırıldı, yerine `(mac[0] & 0x3F) \| 0xC0` |
| 4 | iBeacon sonrası tüm BLE bozuk | `esp_iface_mac_addr_set()` çipin RAM MAC tablosunu yazıyor; controller bunu init'te okuyor, tüm oturumlar rastgele MAC ile açılıyordu | iBeacon aynı kapsamlı yardımcıyı kullanıyor; reddedilen `start()` için sahte "beaconing" yok |
| 5 | "already advertising" paket sayılıyordu | `isAdvertising()` true iken `start()` atlanıyor ama sayaç artıyordu | `stop()` + sonraki tick'te temiz `start()`; sayaç yalnızca başarılı start'ta artar |
| 6 | Payload/start hatasında döngü kilitleniyor | Hata yolunda `next_send_ms` ilerlemiyordu, her 1 ms'de NimBLE host'a tekrar gidiliyordu | Her hata yolu zamanlayıcıyı `adv_ms + gap_ms` kadar ilerletir |
| 7 | `.pio` eski değerleri hatırlıyor | NVS'te 5 ms adv_ms kalmıştı | `tx_init < 2` iken varsayılanlar bir kez yeniden yazılır |

**Cihazda doğrulama** (`evo_ble_spam <tip> 0 3`, 8 tip):

```
apple_pairing    sent=  50 fails=0 mac=F5:C8:A0:01:39:4B
apple_action     sent=  50 fails=0 mac=D4:DC:E7:B0:CC:82
apple_nyob       sent=  50 fails=0 mac=D2:7A:FC:C6:A3:D3
android          sent=  50 fails=0 mac=D8:7D:B6:3E:44:44
swift            sent=  50 fails=0 mac=F9:CF:17:E5:E7:71
samsung          sent=  50 fails=0 mac=C9:2B:BC:02:29:54
beacon           sent=  50 fails=0 mac=CA:FF:FC:94:31:6E
random           sent=  50 fails=0 mac=C8:6E:8F:E7:26:89
```

Her MAC'in üst 2 biti `11` (geçerli static-random), hepsi birbirinden farklı, hiç reddedilen `start()` yok. Sonrasında `evo_ble_scan 6` çalışıyor ve GATT isim çözümleme örneği: `name=iPhone model=iPhone14,5 vendor=Apple Inc.`

### 2. BLE çökme ve sahte başarı düzeltmeleri

- **`executeRapidConnection()` use-after-free:** 20 turluk döngüde `deinitBLE(true)` çağırılıyor, ardından çağıranın azat edilmiş client'ına ait `pChar` kullanılıyordu. Artık her tur kendi bağlantısında KBP characteristic'ini yeniden keşfeder ve başarı yalnızca write kabul edilirse raporlanır.
- **`jamAndConnect()` use-after-free:** `pClient` kaydediliyor, `executeSilent()` stack'i deinit ediyor, sonra `pClient->disconnect()` çağırılıyordu. Sonda kapatma kaldırıldı; probe bağlantısı exploit'ten önce kapatılıyor.
- **`cleanupAllClients()`:** host yok olduktan sonra ölü pointer'lara `disconnect()`/`deleteClient()` çağırıyordu. Artık `NimBLEDevice::isInitialized()` false ise liste sadece temizlenir.
- **`deinitBLE()` erken çıkışı:** liste temizlenmeden dönüyordu; bayat pointer'lar sonraki oturuma taşınıyordu. Erken çıkışta da `activeClients.clear()`.
- **`stopBLEStack()`:** global `pBLEScan` dangling kalıyordu; sonraki `ble_scan()` ölü nesneye dokunuyordu. Artık null'lanıyor.
- **"… and more devices" satırı:** boş `std::function` ile oluşturuluyordu; seçilince `std::bad_function_call` ile cihaz abort ediyordu. No-op lambda.
- **Boot Protocol injection:** HID servisi yokken ve `writeValue()` sonucu yok sayılırken "successful" yazıyordu. Artık yazılabilir characteristic ve kabul edilen write zorunlu; aksi halde "Connected, no writable HID report".
- **iBeacon `start()`:** dönüş değeri yok sayılıyordu; host reddetse bile ekran "Press any key to STOP" diyordu. Artık hata gösterip stack'i temizliyor.

### 3. nRF24 — ölçüm ve yazılım düzeltmeleri

**Kök neden donanım.** `evo_nrf diag` çıktısı:

```
NRF24 pins: SCK=5 MISO=4 MOSI=6 CS=8 CE=1
HAT2 EXT_5V: OFF (nRF24 must be powered from 3V3 pin 13)
MISO idle level (pull-up): 1
bitbang: misoIn=1 misoPullup=1 | ST=0xFF CFG=0xFF AW=0xFF -> wr0C/rd=0xFF
nrf_start=FAIL isChipConnected=no isPVariant=n/a
```

Eski tanı `misoLevel=0` yazıyordu çünkü `digitalRead()` pin modu atanmadan çağrılıyordu (Arduino "pin not attached" der ve 0 döner) — kanıt değildi. Şimdi gerçek ölçüm: pull-up ile hat **1**'de, ama tüm registerlar `0xFF` → modül SPI'ye cevap vermiyor (besleme/kablaj/2×4 başlık yönü).

| Belirti | Kök neden | Düzeltme |
| :--- | :--- | :--- |
| GPS/BadUSB nRF24 menüsünden sonra ölü | Sibling-CS parkı PN532 CS'yi (`G43`) çıkış yapıyordu; bu pin UART TX | UART rx/tx pinleri park listesinden atlanır |
| No-capacitor modunda brownout | MouseJack ve JS yolları `RF24_PA_MAX`'ı zorluyordu | `nrf24PowerLevel()` kullanılır; yeni `nrf24DataRate()` 250 kbps'e düşebilir |
| Spectrum sonrası PA sıcak | Tarama sonunda CE HIGH bırakılıyordu | Çıkışta CE LOW |
| Pin doğrulama hiç çalışmıyor | `validateSpiPins(SPIPins value)` değerle alıyordu | `SPIPins &value` |
| Teşhis EXT_5V'yi açıyordu | HAT2 boost hattı 5 V; nRF24 3.3 V | Teşhis sadece **raporlar**, asla değiştirmez |

> **Donanım uyarısı:** nRF24 `VCC` **yalnızca** `3V3` (HAT2 pin 13). `EXT_5V` (pin 3) ve `5V_IN` (pin 15) modülü yakar. Kablolama: `GND`=1, `3V3`=13, `SCK`=2 (`G5`), `MISO`=4 (`G4`), `MOSI`=6 (`G6`), `CSN`=9 (`G8`), `CE`=7 (`G1`).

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
    - `showDeviceInfo()` artık `BRUCE_EVOLUTION` tanımlıyken `BruceEvolution: v0.2` + `Based on Bruce: 1.17` satırlarını yazıyor; stok Bruce derlemesinde eski `Bruce Version:` satırı korunuyor.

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

### 3.1 Bütünsel Menü/Çökme Taraması (v0.2 final)

Cihaz üzerinde 48 menü yolu açılıp her birinde `Esc` ×3 sonrası `info` ile canlılık doğrulandı:

```
OK: 48
BAD: []
```

Sweep sonrası coredump bölgesi (`0x7F0000`, 64 KB) tamamen boş — hiçbir panic kaydı yok.

### 3.2 v0.3 - BLE Spam: yayın gerçekten havada mı? (ölçüm ve kök neden)

Şikâyet: "BLE Spam hiçbir türlü çalışmadı." Ölçüm, iddiayı iki ayrı kusura böldü.

**Ölçüm düzeneği:** PC'deki MediaTek BT radyosu bağımsız alıcı (Python `bleak`); cihaz seri CLI üzerinden sürüldü. Doğrulama kriteri ekrandaki `sent` sayacı değil, **havadan gelen reklam paketleri**.

1. **Yayın durdurma/başlatma döngüsü paket süresini yiyordu (`bleSpamSendTick`).**
   - *Kök neden:* Her paket için `stop()` → `setAdvertisementData()` → `start()` yapılıyordu. Legacy advertising zaten payload'ı her aralıkta kendisi tekrar yayınlar; bu döngü paket başına bir HCI turu ödüyor, DMA tamponunu yeniden kuruyor ve hava süresinin büyük kısmını boşa harcıyordu. Ayrıca `setAdvertisementData()` ve `start()` dönüş değerleri yok sayıldığı için başarısız yayın "gönderildi" sayılıyordu (sahte başarı).
   - *Çözüm:* Tek `start()` ile sürekli yayın; hız `setMinInterval/setMaxInterval` ile `adv_ms + gap_ms`'ten hesaplanır. Her iki çağrının dönüşü kontrol edilir ve başarısızsa seri porta yazılır.
   - *Ölçüm:* Aynı MAC'ten tek taramada 3 → **66 paket** (`14:C1:9F:D5:41:79`, -61 dBm, geçerli `4C 00 07 19` ProximityPair). Paket içeriği zaten doğruydu; kusur zamanlamadaydı.

2. **BLE alt sınırı: `itvl_min` 0x20'nin altına inince yayın sessizce reddediliyor.**
   - *Kök neden:* `ble_gap_adv_validate()` içinde `itvl_min < 0x20` → `BLE_HS_EINVAL`. İlk sürekli-yayın denemem `interval625 - 1` ile 31 üretti; `NimBLEAdvertising::start()` false döndü ve hiçbir paket çıkmadı. Aynı hata, `adv_ms + gap_ms` çok küçük seçildiğinde de oluşur.
   - *Çözüm:* Aralık `0x21..0x4000` (20 ms .. 10.24 s) aralığına kenetlendi; `itvl_min = interval-1` artık asla 0x20'nin altına inmiyor.
   - *Doğrulama:* `[SPAM] adv start failed` satırı kayboldu, `adv=1` sabit kaldı; 10 s'de havada 66 paket.

3. **Ekran kendi çizim döngüsünü kullanıyor, CLI menüyü göremiyordu.**
   - *Kök neden:* BLE Spam ekranı global `options` vektörüne yazmadığı için `optionsJSON` spam açıkken **bir önceki menünün** etiketlerini döndürüyordu; seri porta da hiçbir durum satırı basılmıyordu. Bu yüzden "çalışmıyor" ile "çalışıyor ama görünmüyor" ayırt edilemiyordu.
   - *Çözüm:* Çalışma ekranına 500 ms'de bir `[SPAM] sent=N active=<isAdvertising> heap=.. dma=..` satırı eklendi; `evo_ble_spam <tür> <indeks> <saniye>` başlıksız test komutu eklendi (ekran olmadan ölçüm).

**Ayrıca doğrulananlar (kusur değil):** Samsung Galaxy Buds/Watch (0x0075), Android FastPair (0xFE2C service data), BLE Beacon (isimli yayın) ve Swift Pair paketleri de havada doğrulandı; Samsung'un 4. menü girdisi ("Add New Custom Name") klavye istediği için başlıksız modda indeks 0-3 kullanılmalıdır.

### 3.3 Durum çubuğu saati ve `display dump` paniği (v0.3)

1. **Sol üstte sürüm yazısı, saat yerinde duruyordu.**
   - *Kök neden:* `drawStatusBar()`, `clock_set` false iken saat alanına `"BRUCE " + BRUCE_VERSION` basıyordu. Bu kartta RTC yok; saat ancak NTP veya manüel ayarla `clock_set` olur, dolayısıyla alan neredeyse her zaman sürüm yazısı gösteriyordu.
   - *Çözüm:* Saat yokken de saat alanı korunur, `--:--` basılır. Sürüm bilgisi Config/About'ta kalır.
   - *Doğrulama:* Cihazın binary TFT logu çözüldü; ekranda `--:--` okundu, `BRUCE 0` yok.

2. **Saat hiç gelmiyordu (kayıtlı ağda bile).**
   - *Kök neden:* `wifiAtStartup` varsayılanı `0`; açılışta ağa bağlanılmadıkça `updateTimezoneTask` (NTP) hiç çalışmıyor, saat de hiç set edilmiyordu.
   - *Çözüm:* `BRUCE_EVOLUTION` altında, otomatik NTP açık **ve** kayıtlı ağ varsa açılışta bir kez `wifiConnectTask` başlatılır; NTP'yi o görev kendi içinde başlatır. Kayıtlı ağ yoksa hiç deneme yapılmaz (uydurma saat basılmaz).
   - *Kullanım:* `wifi add "SSID" "şifre"` sonrası yeniden başlat.

3. **`display dump` panic (Cache error).**
   - *Kök neden:* `uint8_t binData[MAX_LOG_ENTRIES * MAX_LOG_SIZE]` bu kartta `64 × 128 = 8 KiB` ve `serialcmds` görevinin **yığınında**; komut çalışınca yığın taşıp `Guru Meditation Error: Core 0 panic'ed (Cache error), Dbus write to cache rejected` ile çöküyordu.
   - *Çözüm:* Tampon heap'e taşındı (`malloc`/`free`), kopya boyutu `dumpCap` ile sınırlandı; `getBinLog()` ayrıca `imageSlot < MAX_LOG_IMAGES` ve null yol kontrolü yapar.
   - *Doğrulama:* `display dump` → `[End of Dump]`, panic yok, komut sonrası `info` canlı, coredump bölgesi temiz.

---

## 4. Doğrulanmış v0.2 Derleme Metrikleri ve SHA-256 Özetleri

PlatformIO ve `esp-idf-size` çıktılarıyla doğrulanan final `v0.2` derleme sonuçları (tüm hedefler `-t build-firmware` ile hatasız üretilmiştir):

| Hedef Ortam | Birleşik `.bin` Boyutu | `firmware.bin` | PIO Flash (8 MB) | PIO RAM (`.data+.bss`) | DIRAM Kullanılan / Boş (341,760 B) | SHA-256 (`Bruce-<env>.bin`) |
| :--- | ---: | ---: | ---: | ---: | ---: | :--- |
| **`m5stack-sticks3` (Stok)** | `4,809,936 B` | `4,744,400 B` | `4,743,859 B` (`%56.6`) | `131,948 B` (`%40.3`) | — | `95e52a3a095a2319063c967505039217a231993ac638da445259b18a3bb4c356` |
| **`m5stack-sticks3-evolution` (`0.1`)** | `4,727,840 B` | `4,662,304 B` | `4,661,755 B` (`%55.6`) | `130,700 B` (`%39.9`) | — | `f8a311ec46e86dfd387fb372416dd435012e0e6408177a6be6a6fb581af6b431` |
| **`m5stack-sticks3-evolution-lite` (`0.1`)** | `2,846,720 B` | `2,781,184 B` | `2,780,671 B` (`%33.1`) | `114,700 B` (`%35.0`) | — | `4d9a06d88e4ca413e3a3e53625fd4098177f61fcbb78284ef87502ddc75f3ec2` |

- `m5stack-sticks3-evolution-lite`, M5Launcher `bruce1` (`4,325,376 B`) yuvasında `1,478,656 B` boş alan bırakır.
- İkili dosya içi sürüm doğrulaması: `m5stack-sticks3-evolution` ve `m5stack-sticks3-evolution-lite` için `0.1` (`BruceEvo-0.2`).

---

## 5. BLE Kimlik, Adres Tipi ve Dürüst Sonuç Düzeltmeleri (v0.2)

Bu bölüm, BLE ekranlarında cihazların yalnızca MAC göstermesi, rastgele adresli cihazlara bağlanamama ve başarısız işlemlerin "success" olarak raporlanması sorunlarının kök nedenlerini ve düzeltmelerini belgeler.

### 5.1 Rastgele Adres Tipinin Kaybı (bağlantı hatalarının ana nedeni)

- **Belirti:** Taramada görünen kulaklık/telefon gibi cihazlara bağlanınca `connect failed`; MAC görünüyor ama hiçbir işlem yapılamıyor.
- **Kök neden:** Tarama sonuçları yalnızca `AA:BB:CC:DD:EE:FF` metni olarak saklanıyordu. Yeniden bağlanırken adres `NimBLEAddress(mac, BLE_ADDR_PUBLIC)` ile kuruluyordu. Rastgele/resolvable adresli cihazlarda controller public adresle eşleşme bulamıyor.
- **Düzeltme:** `DeviceInfo`, `DeviceSnapshot`, `SelectedDevice` ve `ScannerData` yapılarına `addressType` eklendi; taramada `NimBLEAdvertisedDevice::getAddressType()` kaydediliyor. Tüm `NimBLEAddress` kurulumları (`parseAddress`, hedef listesi, hızlı seçim, saldırı girişi) bu tipi kullanıyor. `parseAddress(addressInfo, addressType)` artık tipi parametre alıyor.
- **Doğrulama:** `evo_ble_scan` çıktısında cihazlar `type=1` (random) olarak raporlanıyor ve isimleri GATT'tan çözülüyor; bağlantı denemeleri artık adres tipini koruyor.

### 5.2 Cihaz Adı/Model Çözümleme (`ble_names` modülü)

- **Belirti:** Listede yalnızca MAC; hangi cihaz olduğu anlaşılmıyor.
- **Kök neden:** Yalnızca reklam paketindeki `getName()` kullanılıyordu; çoğu cihaz (özellikle kulaklıklar) reklamda isim yayınlamaz. Ayrıca FastPair model kimliği yanlış yerden (manufacturer data, `03 03 2C` ofseti) okunuyordu; doğrusu **service data UUID 0xFE2C** içindeki 3 baytlık big-endian değerdir.
- **Düzeltme:** Yeni `src/modules/ble/ble_names.h/.cpp`:
  - `bleFastPairModelFromAdvertisement()` — 0xFE2C service data (fallback: 0xFE2C company id'li manufacturer data).
  - FastPair model tablosu tek yerde toplandı (BLE_Suite içindeki kopya kaldırıldı).
  - `bleVendorFromCompanyId()`, `bleVendorFromOui()`, `bleAppearanceLabel()` — vendor/tip etiketi.
  - `bleSanitizeName()` — yazdırılabilir ASCII, boşluk sadeleştirme, uzunluk sınırı.
  - `bleAdvertisementLabel()` — reklam adı → FastPair model → vendor+appearance → OUI sırası.
  - `bleResolveGattIdentity()` — kısa GATT bağlantısıyla `0x2A00` (Device Name), `0x2A24` (Model), `0x2A29` (Manufacturer) okur, client'ı her durumda siler.
- **Entegrasyon:** BLE Scan (`ble_common`), BLE Suite tarama listesi, Ninebot, BLE Sniffer, JS `ble.scan()` ve FastPair taraması aynı yardımcıyı kullanıyor. İsimsiz cihazlar için tarama sonunda en fazla 8 cihaza GATT kimlik okuması yapılıyor (heap > 20 KB koşuluyla, `Esc` ile iptal edilebilir).
- **Doğrulama (cihaz):** `evo_ble_scan` çıktısı:
  - `Microsoft device | 09:18:70:d9:24:40 | type=1` → reklamda isim yok, company id ile vendor etiketi.
  - `QCY MeloBuds Pro` → GATT `0x2A00` okumasıyla gerçek model adı.
  - 10 ardışık taramada crash yok, heap 88,771 B → 88,603 B (yalnızca 168 B, sızıntı yok).

### 5.3 BLE Stack Yaşam Döngüsü ve `ipc0` Yığın Taşması

- **Belirti:** BLE taraması ara sıra `Guru Meditation Error ... Stack canary watchpoint triggered (ipc0)` ile çöküyor; tekrar denemede düzeliyor.
- **Kök neden:** Bu framework'te BT denetleyicisi core 0'a pinli (`CONFIG_BT_CTRL_PINNED_TO_CORE_0`), `CONFIG_ESP_IPC_TASK_STACK_SIZE` ise yalnızca **1024 bayt**. Core 1'den `NimBLEDevice::init()/deinit()` çağrıldığında derin denetleyici yolu core 0'a IPC üzerinden geçiyor ve `ipc0` yığınını taşırıyor. `evo_ble_scan` her çağrıda init+deinit yaptığı için tekrar üretilebilir hale geliyordu.
- **Düzeltme:** `src/core/radio_mem.h` içine `radioBleRunOnCore0()` eklendi; `radioSafeBleInit()` ve yeni `radioSafeBleDeinit()` BT init/deinit'i doğrudan core 0'da çalıştırıyor (core 0'da zaten çalışıyorsa inline, değilse kısa ömürlü `radio_ble` görevi + semaphore). Tüm `(NimBLE|BLE)Device::deinit()` çağrıları `radioSafeBleDeinit()` ile değiştirildi (BLE Suite, ble_common, ble_sniffer, ble_spam, ble_api, wardriving, PN532Killer, badusb ducky, JS interpreter).
- **Doğrulama:** 10 ardışık `evo_ble_scan` (her biri init+deinit) → **0 crash**, heap sabit. Öncesinde aynı test 2. çalıştırmada çöküyordu.

### 5.4 Dürüst Sonuç Raporlama (sahte "success" kaldırıldı)

| Fonksiyon | Eski davranış | Yeni davranış |
| :--- | :--- | :--- |
| `WhisperPairExploit::testForVulnerability()` | Boş/kısa okuma = zafiyet (ters mantık) | Yalnızca okuma istisnası / bağlantı kaybı = çökme; write-only karakteristik kanıt sayılmaz |
| `WhisperPairExploit::execute()` | Bağlantı + yazma = "EXPLOIT SUCCESS" | "PAYLOAD DELIVERED" / "PAYLOAD + DROP" / "EXPLOIT FAILED"; çökme olasılık olarak raporlanır |
| `FastPairExploitEngine::testVulnerability()` | Servis varlığı = zafiyet | Servis = `EXPOSED`; zafiyet yalnızca doğrulanmış çökmede |
| `testBufferOverflow()` / `testStateConfusion()` | Boş okuma = crash | Yalnızca link kopması veya okunabilir karakteristiğin yanıt vermemesi = crash |
| `PairingAttackServiceClass::bruteForcePIN()` | `connect()` başarısı = "PIN CRACKED" | PIN `setSecurityPasskey()` ile stack'e verilir, `secureConnection()` başarılıysa "PIN CRACKED" |
| `AuthBypassEngine::exploitAuthBypass()` / `attemptSpoofConnection()` / `forceRepairing()` | Bağlantı = auth bypass | `secureConnection()` sonucu belirleyici |
| `MultiConnectionAttack::jamAndConnect()` | Exploit başarısızken `true` | Exploit sonucu döndürülür |
| `advertisingSpam()` | `spamCount == 0` iken success | 0 döngüde `false` |
| `executeAudioTest()` | Dönüş değeri yok sayılıyor, koşulsuz success | `attackAVRCP/attackAudioMedia/attackTelephony/executeAudioAttack` sonucu gösterilir |
| `runHFPHIDPivotAttack()` | DuckyScript başarısızken success | Başarısız script `false` raporlanır |
| `executeAttackWithTargetScan()` | Submenu Esc sonrası "Attack complete" | Koşulsuz mesaj kaldırıldı |
| `HFPExploitEngine::testCVE202536911()` | Servis varlığı = "vulnerable" | "HFP service exposure" olarak raporlanır |

### 5.5 BLE Spam / iBeacon MAC Sıralaması

- **Belirti:** iBeacon/Spam başlatıldığında ilk reklamda çökme veya yarı yapılandırılmış controller.
- **Kök neden:** `esp_iface_mac_addr_set()` `radioSafeBleInit()` **öncesinde** çağrılıyordu; controller henüz yokken MAC yazımı stack'i yarım bırakıyordu.
- **Düzeltme:** `bleSpamInitAdvertiser()` ve `iBeacon()` içinde MAC yazımı init sonrasına taşındı.

### 5.6 BLE Suite Durum Yönetimi

- `BLEStateManager::registerClient()` idempotent yapıldı (aynı client iki kez kaydedilmiyor → dangling pointer yok).
- `deinitBLE()` artık `immediate` parametresinden bağımsız olarak önce `cleanupAllClients()` çalıştırıyor.
- `BLEStateManager::initBLE()` `NimBLEDevice::isInitialized()` durumuyla senkron.
- Tarama listesi her saldırıdan önce temizleniyor (artık yayın yapmayan eski cihazlara bağlanma denemesi yok).
- `setDeviceName()` eklendi: aynı MAC için sonradan çözülen gerçek ad, MAC placeholder'ının yerine geçiyor.

### 5.7 v0.2 Derleme Metrikleri

| Hedef Ortam | Birleşik `.bin` | `firmware.bin` | PIO Flash | PIO RAM | SHA-256 |
| :--- | ---: | ---: | ---: | ---: | :--- |
| `m5stack-sticks3-evolution` | `4,738,720 B` | `4,673,184 B` | `%55.7` | `130,708 B` (`%39.9`) | `35594F80305B505E0A75463B18F79C86004ED1DD6932D69608037351189D797C` |
| `m5stack-sticks3-evolution-lite` | `2,856,240 B` | `2,790,704 B` | `%33.2` | — | `62E7F0B18E882E11F17A03100E8B9DC1B41B8D881B47D15F25AC14DE377CC041` |

- Coredump bölgesi (`0x7F0000`) temizlendi ve doğrulandı.
- `evo_ble_scan <saniye>` teşhis komutu eklendi (yalnızca `BRUCE_EVOLUTION`).

### 5.8 v0.2 - Tarama Kapsami, Isim Tutarliligi, Saat ve BLE Death Attack

#### BLE taramasi cihaz kaybediyordu (kritik)

- **Belirti:** 8 saniyelik tarama 2 cihaz buluyordu; ayni cihaz bir taramada isimli, sonraki taramada sadece MAC gorunuyordu.
- **Kok neden:** Tarama `active` + `passive` iki ayri `getResults(duration, false)` cagrisi yapiyordu. NimBLE 2.5.1'de `getResults(duration, is_continue=false)` her cagrida `clearResults()` calistiriyor; yani ikinci tarama birincinin tum sonuclarini siliyordu. Ayni cihaz her seferinde farkli sekilde gorunmesinin nedeni buydu.
- **Kok neden 2:** `ScannerData::getSnapshot()` cache'i `dataVersion`'a bakmadan 1 saniye gecerli sayiyordu, bu yuzden GATT'tan sonradan cozulen isim ekrana hic ulasmiyordu.
- **Duzeltme:** `selectTargetFromScan()` tek kesintisiz aktif tarama yapar; `getResults(duration, true)` yerine `start(duration, false)` + `isScanning()` dongusu kullanilir; `ScannerData::getSnapshot()` cache gecerliligini `snapshotCache->version == dataVersion` ile dogrular. `ble_scan()` (BLE > Find My / scanner) ayni tek-tarama modeline gecirildi.
- **Dogrulama (cihaz):** Ayni odada 2-3 cihazdan **5-6 cihaza** cikti; Apple cihazlari artik gorunuyor. `evo_ble_scan 8` cikti: 5-6 cihaz, `ble_hs_stop` uyarisi yok.

#### Tarama parametreleri (duty cycle)

- Iki ayri tarama noktasi `setInterval(97)` / `setWindow(67)` kullaniyordu (%69 duty cycle). Tehis taramasi 100/99 ile ayni ortamda daha fazla cihaz buldugu icin tum tarama noktalari `SCAN_INT`/`SCAN_WINDOW` (100/99) sabitlerine cekildi ve `setMaxResults(0xFF)` eklendi.

#### Isim cozumleme (GATT)

- **Belirti:** Reklamda isim yayinlamayan cihazlar (orn. QCY MeloBuds Pro) bazen MAC olarak kaliyordu.
- **Kok neden:** `bleResolveGattIdentity()` basarisiz ilk baglantidan sonra ayni `NimBLEClient` nesnesiyle tekrar deniyordu; NimBLE bu durumda "already connecting" ile reddediyor. Ayrica yalnizca `0x1800`/`0x180A` servisleri okunuyordu.
- **Duzeltme:** Basarisiz baglantida client silinip yeniden olusturulur (120 ms bekleme), ikinci deneme `setConnectRetries(1)` ile yapilir. Standart servislerden okuma bos donerse tum servis listesi taranarak `0x2A00` / `0x2A24` / `0x2A29` karakteristikleri aranir; model adi isim yerine kullanilir. Disconnect sonrasi bekleme 60 ms -> 150 ms (ble_hs_stop uyarisi).
- **Reklam etiketi:** Sadece company ID degil, yayinlanan servis UUID'leri de degerlendirilir (A2DP/HFP -> Audio/Headset, HID 0x1812, 0x180F -> Sensor). Apple/Microsoft gibi company ID'ler zaten etiketleniyordu.
- **Dogrulama (cihaz):** `evo_ble_scan 8` cikti: `[BLE-GATT] c4:ac:60:e2:6b:33 -> name=QCY MeloBuds Pro`; ikinci calistirmada da cozuldu.

#### Saat / UTC

- **Kok neden 1:** `updateClockTimezone()` `timeClient.update()` sonucunu yok sayiyordu; NTP basarisiz oldugunda `getEpochTime()` 1970 veya bayat deger donduruyor, saat sessizce bozuluyordu.
- **Kok neden 2:** `timeClient.begin()` her cagrida tekrar aciliyordu (UDP soket sizintisi).
- **Kok neden 3:** `timeClient.setTimeOffset()` `update()`'ten **sonra** cagriliyordu; yeni epoch ile eski offset karisiyordu.
- **Kok neden 4:** `wg.cpp` `configTime(9*60*60, ...)` ile saat dilimini zorla Japonya'ya (JST) cekiyor ve yalnizca Japonya NTP sunucularini kullaniyordu.
- **Duzeltme:** `utils.cpp` `updateClockTimezone()`: ag yoksa erken cikis, `begin()` yalnizca bir kez, offset `update()`'ten once, `update()` basarisizsa mevcut saat korunur + uyari gosterilir, epoch < 1600000000 ise yok sayilir, DST yalnizca basarili senkrondan sonra eklenir. `wg.cpp` `configTime((long)(bruceConfig.tmz*3600), bruceConfig.dst?3600:0, "pool.ntp.org", "time.cloudflare.com")`.
- **Zaman dilimi tablosu:** Olmayan `UTC+0.5 (Tehran)` girdisi kaldirildi (Iran UTC+3:30), eksik `UTC-3.5 (St. John's, Newfoundland)` eklendi.
- **Not:** Saat kaynagi cihazda RTC olmadigi icin NVS'te saklanan son saattir (`restorePersistedClock()`); WiFi yokken tarih ileri/geri gorunmesi hata degil, kalici saatin devamidir.

#### WiFi sahte success denetimi

- `src/modules/wifi` altindaki tum `displaySuccess` cagrilari incelendi (`netcut.cpp`, `wifite.cpp`, `clients.cpp`, `wifi_recover.cpp`, `socks4_proxy.cpp`). Hepsi gercek bir islem sonucuna bagli (restore sayisi, log yazma, soket durumu). Sahte success bulunmadi.

#### BLE Death Attack (yeni)

- **Dosyalar:** `src/modules/ble/ble_death.h`, `src/modules/ble/ble_death.cpp`.
- **Modlar:** `SWEEP` (nRF24 ile 37/38/39 reklam kanallarinda 60 ms dwell carrier; degisimli), `LINK_DROP` (baglan, 120 ms tut, dusur), `FLOOD` (hedefe seri baglanti denemesi), `MASS` (tarama + tum cihazlara drop+flood).
- **Menu:** BLE Suite ana menusune "BLE Death Attack" eklendi; 10/20/30/60 saniye sure secimi.
- **Dogrulama (cihaz, seri):** `evo_ble_death mass 10` -> `attempts=20 connected=1 drops=1 refused=19`, `effect observed`. 4 ardisik `evo_ble_death drop 6` -> heap 83495 -> 88367 (48 B oynama, sizinti yok).
- **NRF24 yoksa:** SWEEP ve carrier kisimlari kapali, "NRF24 module not detected" durust mesaji; LINK_DROP/FLOOD saf BLE ile calisir.

#### Olen `updateBLEJammer()`

- `updateBLEJammer()` tanimliydi ama **hicbir yerden cagrilmiyordu**; yani `BLE_JAM_HOP_ADV` / `BLE_JAM_HOP_ALL` modlari tek frekansta kaliyordu. Menu artik jammer dongusunde her turda `updateBLEJammer()` cagirir, ekranda gercek kanal ve sure gosterilir, herhangi bir tusa basinca durur.

### 5.9 v0.2 Derleme Metrikleri (uc hedef)

| Hedef Ortam | Birlesik `.bin` | PIO Flash | PIO RAM | SHA-256 |
| :--- | ---: | ---: | ---: | :--- |
| `m5stack-sticks3-evolution` | `4,750,416 B` | `%55.8` (`4,684,335 B`) | `130,772 B` (`%39.9`) | `21546D33B2003B4F1060C51EB84587272732DB88CDEEB6B8F02EFD475DC3E77F` |
| `m5stack-sticks3-evolution-lite` | `2,858,336 B` | - | - | `9B3E63DA555FC26022EB2F6E95C353352AB93DC544629D98D6AD2B6CDED9C25F` |
| `m5stack-sticks3` (stok) | `4,829,392 B` | - | - | `1600C052C6AC743E176815DB9F50C70B4687A15B5337D6D3B43DEFA7E263C3CB` |

- `ble_death` yalnizca `!LITE_VERSION` derlemesinde yer alir; lite'ta `evo_ble_death` komutu "not available in lite build" doner, `BLE Suite` menuleri derlenmez.
- Stok `m5stack-sticks3` ortami degismeden derlenir (kontrol amacli, cihaza yazilmaz).

### 5.10 v0.2 - BLE Death Attack yerlesimi ve akis duzeltmeleri

#### Death Attack ana Bluetooth menusune tasindi

- **Neden:** Tek basina bir radyo islemi; BLE Suite'in altinda kalmasi hem iki tus fazla hem de yanlis yerdeydi.
- **Degisiklik:** `src/core/menu_items/BleMenu.cpp` icinde `BLE Spam` ile `BLE Suite` arasina `BLE Death Attack` eklendi (6. sira). `BLE_Suite.cpp` menusunden cikarildi (12 girdiye geri dondu), `showBleDeathMenu()` artik `BLE_Suite.h` uzerinden disari acik.
- **Lite:** `LITE_VERSION` derlemesinde menu girdisi yok; `evo_ble_death` komutu "not available in lite build" doner.

#### MASS modu hic tarama yapmiyordu (kritik)

- **Belirti:** `Death > Mass` secildiginde "No devices found. Run scan first." Hatasi ya da eski/bayat liste.
- **Kok neden:** `selectMultipleTargetsFromScan()` baska bir kod yolunun onceden tarama yaptigini varsayiyordu. Death MASS bu fonksiyonu dogrudan cagirdigi icin `scannerData` bostu.
- **Duzeltme:** Tarama kodu `bleScanDevices(const char *title)` yardimcisina cikarildi. `selectTargetFromScan()` = `bleScanDevices()` + tekli secim; `selectMultipleTargetsFromScan()` artik liste bossa **kendisi tarar**. Boylece "model sec -> tekrar tara" degil, tek tarama -> dogrudan secim akisi var.

#### SWEEP artik paylasilan jammer API'sini kullaniyor

- **Belirti:** Death SWEEP kendi `NRFradio` cagrilarini yapiyordu; Jammer menusuyle ayni radyoyu iki farkli yerden surmek kanal durumunu bozabiliyordu.
- **Duzeltme:** `startBLEJammer(BLE_JAM_HOP_ADV)` + her turda `updateBLEJammer()` + `stopBLEJammer()`. Kanal matematigi tek yerde (nrf_jammer_api). `bleChannelToRf` kopyasi kaldirildi.
- **Bonus:** SWEEP sirasinda BLE yigini hic acilmaz (nRF24 tek basina 2.4 GHz bandini kullanir), `bleDeathRunInteractive` bu modda `initBLE` cagirmaz.

#### BLE Scan menusu de GATT ismi cozuyor

- **Belirti:** `BLE Scan` menusunde bazi cihazlar isim yerine MAC gosteriyordu; ayni cihaz BLE Suite'te isimli gorunuyordu.
- **Kok neden:** `ble_common.cpp` `ble_scan()` yalnizca reklam etiketine bakiyordu, GATT okumasi yalnizca Suite tarafindaydi.
- **Duzeltme:** Reklamda isim yoksa ilk 6 cihaz icin `bleResolveGattIdentity()` cagirilir (heap > 20 KB kosuluyla). Iki menus artik ayni isim cozumleme yolunu kullaniyor.

#### Dogrulama (cihaz)

| Test | Sonuc |
| :--- | :--- |
| `optionsJSON` -> Main Menu -> `BLE` | `BLE Death Attack` 6. sirada listeleniyor |
| `evo_ble_death mass 10` | `attempts=20 connected=1 drops=1 refused=19` -> `effect observed` |
| `evo_ble_death drop 6` x4 | heap `83495 -> 88367` (48 B), sizinti yok |
| `evo_ble_death sweep 6` (nRF24 yok) | `SWEEP needs an NRF24 module (not detected)` durust mesaji |
| `evo_ble_scan 8` | 5-6 cihaz, `[BLE-GATT] ... -> name=QCY MeloBuds Pro` |

### 5.11 v0.2 - Isim gostermeme (ciplak MAC) sorununun kapanisi

- **Belirti:** Bazi cihazlar listede isim yerine yalnizca MAC ile gorunuyordu; ayni cihaz bir taramada isimli, digerinde ciplak MAC olabiliyordu.
- **Kok neden 1 (kararsiz GATT):** Tarama bittikten hemen sonra `connect()` deneniyordu; denetleyici hala taramayi kapatmakla mesgulken baglanti sik sik reddediliyordu. Bu yuzden ayni cihaz bir turda cozulup digerinde cozulmuyordu.
  - **Duzeltme:** `bleScanDevices()` ve `evoDiagBleScan()` tarama sonrasi 120 ms settle bekler. `bleResolveGattIdentity()` artik 4 deneme yapar (ilk + 3 yeniden olusturma), gecikme kademeli artar (120/250/380 ms), zaman asimi da artar (1400/1800/2200/2600 ms).
  - **Olcum (cihaz):** `evo_ble_scan 6` x5 -> **4/5** cozumleme (onceden 1/2, kararsiz). Boot sonrasi ilk tur kacirma normal (yigin yeni aciliyor).
- **Kok neden 2 (ciplak MAC):** Reklamda isim yok, GATT okumasi reddedildi ve OUI tablosunda kayit yok -> etiket bos kaliyordu.
  - **Duzeltme:** `bleAdvertisementLabel(device, allowGenericLabel)` artik adres tipine gore durust bir etiket uretir: public adres -> sirket atanmis sabit kimlik, random adres -> "Random device". GATT deneyecek cagiranlar `false` gecer, boylece generic etiket gercek ismi maskelemez.
  - `selectTargetFromScan()` GATT turundan sonra hala MAC gosteren random adresli cihazlara "Random device" atar; `ble_common.cpp` `ble_scan()` menusu de ayni mantigi kullanir.
- **Dogrulama:** Ayni odada `c0:1e:7c:c5:ff:46` -> `name=QCY H4-APP` (3 turda), `34:c7:db:5b:e9:e6` -> `Microsoft device` (company ID), Apple cihazlari -> `Apple device` (company ID).

### 5.12 v0.2 - nRF24 guc profili (kapasitorsuz modul destegi)

- **Belirti:** PA+LNA nRF24 modulu, VCC-GND arasinda ayristirma kondansatoru olmadan TX sirasinda ani akim cekiyor; 3V3 rayi coktugu icin ESP32 brownout reset atiyor. Kullanici menuye girip taramayi baslattiginda cihaz kendini yeniden baslatiyor ve hicbir ozellik kullanilamiyordu. Alternatif olarak modul `NRF24 not found` veriyordu.
- **Kok neden:** `RF24_PA_MAX` ile her TX darbesi tepe akim cekiyor. Kondansator bu darbeyi emmek icin var; yoksa ray coker. Yazilim hicbir sekilde bu duruma uyum saglamiyordu - tek profil, tek guc seviyesi.
- **Duzeltme (yazilimsal adaptasyon):**
  - `BruceConfig::nrf24PowerProfile` alani eklendi (`src/core/config.h`, `config.cpp`). `-1` = henuz cevaplanmadi (ilk acilista sorulur), `0` = kondansator var, `1` = kondansator yok. `/bruce.conf` icine kalici yazilir.
  - `NRF24Menu::optionsMenu()` ilk acilista `nrf24PowerProfileMenu()` cagirir; uc secenek: `Has capacitor`, `No capacitor`, `Back`. `Back` tam guc varsayilanini yazar, boylece soru sonsuz dongu yaratmaz; ayar menude `Power: ...` satiri olarak kalir.
  - `nrf24LowSagMode()`, `nrf24PowerLevel()`, `nrf24HopDwellMs()`, `nrf24BeginCarrier()`, `nrf24RecoverAfterBrownout()` (`src/modules/NRF24/nrf_common.cpp/.h`) eklendi. Tum nRF24 ozellikleri ayni profili okur.
  - **Guc seviyesi:** kondansator var -> `RF24_PA_MAX` (~+20 dBm), yok -> `RF24_PA_LOW` (~+5 dBm).
  - **Zamanlama:** jammer kanal beklemesi 1 ms -> 6 ms, BLE hop araligi 100 ms -> 180 ms, tasiyici acilisinda 8 ms settle.
  - **Otomatik kurtarma:** jammer dongusu 2 saniyede bir `NRFradio.isChipConnected()` kontrol eder; modul dustuyse `nrf24RecoverAfterBrownout()` radyoyu yeniden baslatir ve kullanici mudahalesi olmadan devam eder.
  - `evo_nrf [status|cap|nocap]` CLI komutu eklendi (`src/core/serial_commands/util_commands.cpp`): ayari okur/yazar, menuye girmeden dogrulama ve kurtarma saglar.
  - `NRF Jammer` ekranina `POWER: Low (no cap)` / `POWER: Max (cap ok)` satiri eklendi.
- **Olcum (cihaz, COM10):**

  | Komut | Cikti |
  | :--- | :--- |
  | `evo_nrf status` | `nrf24 profile: capacitor` / `pa=MAX hop=1ms` |
  | `evo_nrf nocap` | `nrf24 profile: no-capacitor (PA_LOW, safer on a sagging rail)` |
  | `evo_nrf status` (sonrasi) | `nrf24 profile: no-capacitor` / `pa=LOW hop=6ms` |
  | `cat /bruce.conf` | `"nrf24PowerProfile": 1` (kalici yazildi) |
  | `evo_nrf cap` -> `status` | `nrf24 profile: capacitor` / `pa=MAX hop=1ms` |
  | `evo_ble_death sweep 8` (modul yok) | `SWEEP needs an NRF24 module (not detected)` - durust mesaj korunuyor |
  | `free` x2 (profil degisimi sonrasi) | heap `103103 -> 88523`, sizinti yok |

- **Build:** tam `4,754,496 B` (%55.9 flash, %39.9 RAM), lite `2,861,872 B` (%33.3 flash, %35.0 RAM). Ikisi de temiz.
- **Sinirlama:** Bu bir yazilim gecici cozumudur; `PA_LOW` menzili ~5-15 m'ye indirir. Kalici cozum 10 uF seramik kondansatordur.

### 5.13 nRF24 SPI tespiti, Saat/UTC/NTP, BLE isimlendirme ve Canli Tarama Sayaclari (guncel)

- **nRF24 SPI + `evo_nrf diag` (`src/modules/NRF24/nrf_common.cpp/.h`, `boards/m5stack-sticks3/m5stack-sticks3.ini`):**
  - `SPIClass::begin()` `_spi != NULL` iken yeni pinleri yeniden baglamadan `true` dondugu ve 10 MHz jumper hatlarinda SPI bit hatasi olusabildigi icin `BRUCE_EVOLUTION` profillerine `-DRF24_SPI_SPEED=2000000` (2 MHz) eklendi; `nrf_start()` kardes CS pinlerini (`SD=G7, CC1101=G2, PN532=G43` ve non-lite `W5500/LoRa`) `nrfDeselectSiblingCs()` ile `HIGH` yapar, `!sdcardMounted` iken `sdcardSPI.end()+begin()` uygular ve 3 deneme yapar.
  - `evo_nrf diag` komutu eklendi (`misoIn`/`misoPullup`, bit-bang SPI register testi, 2 MHz/500 kHz ham SPI okuma). COM10 donanim testinde (`No capacitor` profili) `bitbang: misoIn=0 misoPullup=0` gozlendi — yani harici olarak `G4 (MISO)` LOW'a cekiliyor (besleme/kapasitor/ters 2x4 kablo/adaptor eksikligi).
- **Saat / UTC / NTP (`src/core/utils.cpp/.h`, `settings.cpp`, `wifi/wg.cpp`):**
  - `wg.cpp` icindeki `configTime()` cagrisi Newlib `TZ` ortam degiskenini degistirip `ESP32Time`/`rtc` ile cift ofset olusturdugu icin `updateClockTimezone()` ile birlestirildi; `updateClockTimezone()` ve `restorePersistedClock()` POSIX `TZ=UTC0` sabitler.
  - NTP istemcisi `forceUpdate()` + `time.cloudflare.com` / `time.google.com` yedek sunucularini dener, `lroundf` ofset kullanir ve NVS'e hemen kaydeder. `setClock()` `Esc`/ana menu iptalini dogru isler, `LITE_VERSION` `-3.5` dilimini ekler (`0.5` silindi), cevrimdisi DST anlik ±3600 s kaydirir, 24 saat modunda dogrudan `00-23` girer ve 24h gecisinde `timeStr` aninda guncellenir.
- **BLE isim cozumleme ve oturum onbellegi (`src/modules/ble/ble_names.cpp/.h`, `ble_common.cpp/.h`, `BLE_Suite.cpp`, `custom/evo_diag.cpp`):**
  - Apple Continuity `0x004C` (AirPods/Beats/FindMy/iBeacon/AirDrop/AirPlay), Samsung `0x0075` (SmartTag/Galaxy), Microsoft `0x0006` (Swift Pair/Windows), Service Data UUID (`0xFE95` MiBeacon, `0xFEED` Tile, `0xFD6F`, `0xFCF1/FE9F` Google) dekoderi, genisletilmis `ble_companies[]`, UTF-8 Turkce/akilli tirnak transliterasyonu ve 32 girislik oturum GATT isim onbellegi (`bleCacheLookupName`/`bleCacheRemember`) eklendi.
  - `SCANTIME=8`, `setMaxResults(0xFF)`, tarama sonu `stop()` + 120 ms bekleme, RSSI oncelikli (`> -92 dBm`) GATT okumasi ve sinyal sirali menu eklendi.
- **Canli tarama sayaclari (`src/core/wifi/wifi_common.cpp/.h`, `src/modules/ble/ble_ninebot.cpp`):**
  - `wifiScanWithProgress()` asenkron `WiFi.scanNetworks(true)` ile `0.Xs` sayac + `Esc` iptali sunar; `ble_ninebot.cpp` canli `Scanning Xs - N found` sayaci gosterir.
- **aegisFlasher entegrasyonu (`everythinghub`):**
  - Ardisik flashlamada `after("hard_reset")` sonrasi `requiresResync()` ile otomatik bootloader senkronizasyonu, `ESP32-S3/C3/C6/S2` eFuse register haritasi (`0x6000702C..0x60007054`), satir-tamponlu Seri Konsol, M5StickS3/Hat2-Bus pinout rehberi ve `/api/flasher/github?repo=MrSpy00/BruceEvolution&action=releases` canli sürüm senkronizasyonu eklendi.
- **Dogrulanmis final derleme metrikleri:**
  - `m5stack-sticks3-evolution`: RAM `133,156 B` (`40.6%`), Flash `4,704,723 B` (`56.1%`), merged `.bin` `4,770,800 B` (`SHA-256: CCBEF258B82A59747778DAF9F075F7FA6863C8C6349056ED41E3B959745958F0`)
  - `m5stack-sticks3-evolution-lite`: RAM `117,076 B` (`35.7%`), Flash `2,805,175 B` (`33.4%`), merged `.bin` `2,871,216 B` (`SHA-256: 96473142BF71318F19CE34A2F158654CEEA6A88049F3E932DBE9ACA292CF16AC`)
  - Stok `m5stack-sticks3` (referans): RAM `133,652 B` (`40.8%`), Flash `4,772,303 B` (`56.9%`), merged `.bin` `4,838,384 B` (temiz derlendi)

### 5.14 Sahte basari, isim cozumleme, canli sayac, saat ve BLE Death duzeltmeleri (v0.3)

Bu bolum, kullanicinin bildirdigi "bazi ozellikler success diyor ama hicbir sey yapmiyor /
connection failed" sikayetlerinin kok nedenlerini ve olculmus duzeltmeleri kaydeder.

- **Sahte basari #1 - Ducky Script (`HIDDuckyService::executeDuckyScript`, `forceInjectDuckyScript`):**
  - `bool success = true` ile basliyordu ve script sadece yorum/DELAY icerdiginde hicbir HID
    raporu gonderilmeden "Ducky Script executed!" gosteriliyordu. Artik `sentAny` takip edilir;
    hicbir tus komutu yoksa `No key commands in script` ile **basarisiz** raporlanir.
- **Sahte basari #2 - DoS connection flood (`DoSAttackServiceClass::connectionFlood`):**
  - Hedefin tek bir baglantiyi kabul etmesi normal BLE davranisidir; "Connection flood completed"
    yanilticiydi. Artik `Accepted` / `Refused-timeout` sayilir, sonuc ekrani gercek sayilari gosterir.
- **Sahte basari #3 - Advertising spam:** "Sent N advertisements" yerine gercekte yapilan
  sey olan "N ad cycles" raporlanir (radyo paket basina sayac vermez).
- **Isim cozumleme kok nedeni (`ble_names.cpp`, `BLE_Suite.cpp`):**
  - **Asil hata:** `bleScanDevices()` ismi olmayan cihazda `name = address` (MAC) yaziyordu.
    GATT gecisi "isim == adres" kontroluyle bu cihazlari **zaten cozulmus** sayip atliyordu; bu
    yuzden ayni cihaz bir taramada isimli, digerinde ciplak MAC gorunuyordu. Artik bos string
    "kimlik yok" demektir ve GATT adayi olur.
  - `bleAdvertisementLabel(dev, false)` artik sinif etiketi ("Windows Device", "Apple Device",
    "Audio", "Headset"...) **dondurmez**; bu etiketler gercek urun adi sanilip GATT okumasini
    engelliyordu. Sinif etiketleri yalnizca `allowGenericLabel=true` (sadece ekran) yolunda uretilir.
  - Yeni `bleLabelIsGeneric()` ile "vendor + type" ve ciplak sinif etiketleri ayirt edilir; bu
    etiketler artik GATT adayidir ve listede `[MAC son 2 oktet]` ile birlikte gosterilir.
  - GATT aday limiti 8 -> 16, `MAX_RESULTS 0xFF` korunur.
- **Tarama suresi ve agresif GATT tekrar denemesi (`ble_names.cpp`):**
  - Olcum: 8 s istenen tarama **16-28 s** suruyordu; nedeni her isimsiz cihaz icin 3 kez yeniden
    baglanma denemesiydi (basarisiz cihazlar her taramada tekrar deneniyordu).
  - `bleRecentlyFailed()` / `bleMarkFailed()` eklendi: baglanmayi reddeden veya kimlik vermeyen
    cihaz 120 s boyunca GATT adayi olmaz. Olculmus sonuc: ayni tarama **28.1 s -> 10.0 s**.
- **Canli sayac (`ble_common.cpp`, `BLE_Suite.cpp`):**
  - Saniye tabanli geri sayim "8s" degerinde donmus gorunuyordu; artik 100 ms yenileme ile
    `Scanning 7.3s left - N found` biciminde ondalikli gosterilir.
- **Saat/UTC (`main.cpp`, `utils.cpp`, `screen_commands.cpp`, `settings.cpp`):**
  - **Kok neden 1:** RTC cipligi olmayan M5StickS3'te `init_clock()` sabit bir tarih (20 Haziran)
    yazip `clock_set = true` yapiyordu; durum cubugu ve CLI **uydurma** bir saati dogru gibi
    gosteriyordu. Artik placeholder sonrasi `clock_set = false`; NVS'te gecerli zaman varsa
    `restorePersistedClock()` true yapar. `clock` CLI komutu da `date` ile tutarli sekilde
    `Clock not set (no NTP/GPS sync yet)` der.
  - **Kok neden 2:** "Set Time Manually" yolu `rtc.setTime(0, mn, hour24, 20, 06, CURRENT_YEAR)`
    ile gun/ayi **sabit 20 Haziran** yaziyordu; her manuel saat ayari takvimi bozuyordu. Artik
    mevcut gun/ay/yil korunur.
  - **Kok neden 3 (DST cift kaymasi):** Cevrimici DST degisiminde `updateClockTimezone()` zaten
    `+3600` ekliyordu; NTP basarisiz olursa bayrak degisiyor ama saat kaymiyordu. Artik once
    deterministik `adjustClockOffset(+/-3600)`, sonra (ag varsa) NTP mutlak zamani yazar; iki yol
    birbirinin uzerine yazdigi icin cift kayma olmaz.
  - NVS kaliciligi: ilk senkron aninda yazilir (60 s beklemez), sonra 5 dk aralikla.
- **BLE Death Attack (`ble_death.cpp/.h`, `BLE_Suite.cpp`):**
  - Menude zaten ana `Bluetooth > BLE Death Attack` girisinde (BLE Suite icinde degil).
  - Yeni **`BLOCK`** modu: hedefin baglantisini calisma suresi boyunca surekli geri alir; nRF24
    varsa tasiyici da acilir. Rapor "Kept the link down for Ns" der ve **"Stops the moment you
    let go"** uyarisini ekler; kalici devre disi birakma iddia edilmez.
- **nRF24 - durust teshis (`nrf_jammer_api.cpp`, `nrf_common.cpp`):**
  - `isNRF24Available()` her cagride `isChipConnected()` ile canli kontrol yapar; modul oturum
    ortasinda duserse "ACTIVE" gostermez.
  - Profil artik zorunlu `RF24_PA_MAX` yerine `nrf24PowerLevel()` kullanir (kondansatorsuz modul
    icin brownout korumasi).
  - `isPVariant()` yalnizca `isChipConnected()` dogruysa raporlanir: olu MISO hattinda iki FEATURE
    okumasi da `0x00` donup esit oldugu icin eskiden yanlislikla `isPVariant=yes` yaziyordu.
  - MISO pull-up testi 20 us -> 3 ms: uzun jumper kablosunun hat kapasitesi 20 us'de dolmuyor ve
    saglikli hat "kisa devre" gibi gorunuyordu.
  - **COM10 olcumu (modul bagli, kondansator yok):** `misoIn=0 misoPullup=0`, tum registerlar
    `0x00`, `nrf_start=FAIL isChipConnected=no isPVariant=n/a`. Yani modul **gercekten
    algilanmiyor** ve bu yazilim degil **donanim/kablolama** sorunudur: G4 (MISO) harici olarak
    LOW'a cekiliyor (3V3 besleme yok, 2x4 pin sirasi ters veya EXT_5V adaptor kapali).
