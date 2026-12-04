<div align="center">

# BruceEvolution — Dokümantasyon / Documentation

**M5StickS3 (ESP32-S3-PICO-1-N8R8) için Bruce v0.2 tabanlı özel dağıtım**

[Türkçe](#türkçe) · [English](#english) · [Ana README](../README.md) · [Web Flasher](https://www.everythinghub.com.tr/tools/aegisflasher)

</div>

---

## Türkçe

Bu klasör BruceEvolution'un tüm teknik rehberlerini içerir. Her rehber tek başına okunabilir,
ama aşağıdaki sıra en hızlı yolu verir.

### Nereden başlamalı?

| Amacım | Rehber |
| :--- | :--- |
| **Cihaza yazılım yükleyeceğim** | [BUILD-FLASH-RECOVERY.md](BUILD-FLASH-RECOVERY.md) — derleme, `esptool`, 8 MB yedek, kurtarma |
| **nRF24 modülü bağlayacağım** | [NRF24-WIRING.md](NRF24-WIRING.md) — adım adım kablo, kapasitör, doğrulama |
| **Başka bir modül bağlayacağım** | [HARDWARE-AND-WIRING.md](HARDWARE-AND-WIRING.md) — CC1101, SD, PN532, GPS, pin haritası |
| **Menüleri ve tuşları öğreneceğim** | [CONTROLS-AND-MENUS.md](CONTROLS-AND-MENUS.md) — 2 tuşlu kontrol, tüm menüler, Serial CLI |
| **v0.2'de ne düzeldi?** | [BUGS-AND-OPTIMIZATIONS.md](BUGS-AND-OPTIMIZATIONS.md) — kök neden + doğrulama kayıtları |
| **Stok Bruce ile farkı ne?** | [COMPARISON.md](COMPARISON.md) — boyut, RAM, özellik karşılaştırması |
| **M5Launcher kataloğuna ekleyeceğim** | [LAUNCHER-CATALOG.md](LAUNCHER-CATALOG.md) — `catalog.html` kaydı |

### Rehberler

#### [BUILD-FLASH-RECOVERY.md](BUILD-FLASH-RECOVERY.md)
PlatformIO ortamları (`m5stack-sticks3-evolution` / `-lite` / stok), tek komutla birleşik imaj
üretimi, tarayıcıdan flash, `esptool` ile 8 MB tam yedek, flash sonrası doğrulama ve cihaz
açılmazsa kurtarma adımları.

#### [NRF24-WIRING.md](NRF24-WIRING.md)
nRF24L01+PA+LNA modülünün M5StickS3'e **eksiksiz** bağlantısı: doğru modül seçimi, Hat2-Bus
pin numaraları, modül üzerindeki gerçek 2×4 fiziksel pin dizilimi, pin 1'i kesin bulma
(kare ped / süreklilik / diyot testi), ASCII şema, 10 adımlık takma sırası, kapasitör lehimleme,
**kapasitörsüz `Power profile` modu**, kablo/parazit kuralları, üç doğrulama yolu ve sık hatalar.

#### [HARDWARE-AND-WIRING.md](HARDWARE-AND-WIRING.md)
M5StickS3 donanım haritası: 16 pinli Hat2-Bus tablosu, Grove I2C, dahili `sys_i2c`, IR, tuşlar,
USB. CC1101 (iki fiziksel varyant), nRF24, MicroSD (iki varyant), PN532 (üç varyant) ve GPS
bağlantıları. Kritik güvenlik kuralları (5V yasağı, rezerve pinler, brownout) ve hızlı sorun
giderme matrisi.

#### [CONTROLS-AND-MENUS.md](CONTROLS-AND-MENUS.md)
İki tuşlu (`SEL=G11`, `DW=G12`) kontrol haritası, özel ekranlarda tuş davranışı, tüm menülerin
(ne yapar) rehberi, ayar tuzakları ve tam Serial CLI referansı (`115200 8N1`).

#### [BUGS-AND-OPTIMIZATIONS.md](BUGS-AND-OPTIMIZATIONS.md)
Her düzeltmenin **belirti → kök neden → çözüm → ölçüm** kaydı. BLE adres tipi kaybı, GATT isim
çözümleme, `ipc0` yığın taşması, sahte "success" temizliği, tarama kapsamı, saat/UTC,
nRF24 kanal atlama ve güç profili.

#### [COMPARISON.md](COMPARISON.md)
BruceEvolution v0.2 ile resmî Bruce 1.17 ve Apead 1.16.1 arasında boyut, RAM, boot süresi,
menü gecikmesi ve özellik karşılaştırması.

#### [LAUNCHER-CATALOG.md](LAUNCHER-CATALOG.md)
M5Launcher kataloğuna (`catalog.html`) kayıt: `merged` format, kapak görseli, sürümsüz asset
adları ve güncelleme akışı.

### Doğrulama durumu

Tüm rehberler `v0.2` kaynağına göre yazıldı ve şu kontrollerden geçti:

- Her rehberde **0** bozuk karakter (UTF-8 doğrulandı).
- Tüm göreli `.md` bağlantıları mevcut (kırık link yok).
- Pin numaraları `boards/m5stack-sticks3/interface.cpp` içindeki gerçek tanımlarla eşleşiyor.
- Firmware davranışı cihazda (COM10) seri CLI ile doğrulandı.

---

## English

This folder holds every technical guide for BruceEvolution. Each guide stands alone; the table
below is the fastest path.

### Where to start

| I want to… | Guide |
| :--- | :--- |
| **flash the firmware** | [BUILD-FLASH-RECOVERY.md](BUILD-FLASH-RECOVERY.md) — builds, `esptool`, 8 MB backup, recovery |
| **wire an nRF24 module** | [NRF24-WIRING.md](NRF24-WIRING.md) — step-by-step wiring, capacitor, verification |
| **wire any other module** | [HARDWARE-AND-WIRING.md](HARDWARE-AND-WIRING.md) — CC1101, SD, PN532, GPS, pin map |
| **learn the menus and buttons** | [CONTROLS-AND-MENUS.md](CONTROLS-AND-MENUS.md) — two-button control, all menus, Serial CLI |
| **see what v0.2 fixed** | [BUGS-AND-OPTIMIZATIONS.md](BUGS-AND-OPTIMIZATIONS.md) — root cause + verification records |
| **compare against stock Bruce** | [COMPARISON.md](COMPARISON.md) — size, RAM, feature comparison |
| **publish to the M5Launcher catalog** | [LAUNCHER-CATALOG.md](LAUNCHER-CATALOG.md) — `catalog.html` entry |

### Guides

- **[BUILD-FLASH-RECOVERY.md](BUILD-FLASH-RECOVERY.md)** — PlatformIO environments, single-command
  merged image, browser flashing, full 8 MB `esptool` backup, post-flash verification, recovery
  when the device will not boot.
- **[NRF24-WIRING.md](NRF24-WIRING.md)** — complete nRF24L01+PA+LNA wiring: module choice, Hat2-Bus
  pin numbers, the real 2×4 module-side pin order, pin-1 identification (square pad / continuity /
  diode test), ASCII schematic, 10-step procedure, capacitor soldering, the **capacitor-less
  `Power profile` mode**, wire/noise rules, three verification paths and common mistakes.
- **[HARDWARE-AND-WIRING.md](HARDWARE-AND-WIRING.md)** — board map: 16-pin Hat2-Bus table, Grove I2C,
  internal `sys_i2c`, IR, buttons, USB. CC1101 (two physical variants), nRF24, MicroSD (two
  variants), PN532 (three variants) and GPS wiring. Critical safety rules (no 5 V, reserved pins,
  brownout) and a troubleshooting matrix.
- **[CONTROLS-AND-MENUS.md](CONTROLS-AND-MENUS.md)** — two-button control map, per-screen button
  behaviour, what every menu does, setting traps and the full Serial CLI reference.
- **[BUGS-AND-OPTIMIZATIONS.md](BUGS-AND-OPTIMIZATIONS.md)** — every fix recorded as
  symptom → root cause → fix → measurement.
- **[COMPARISON.md](COMPARISON.md)** — BruceEvolution v0.2 versus official Bruce 1.17 and
  Apead 1.16.1.
- **[LAUNCHER-CATALOG.md](LAUNCHER-CATALOG.md)** — M5Launcher catalog entry, `merged` format,
  cover image, version-less asset names and the update flow.

### Verification status

All guides were written against the `v0.2` source and pass these checks: zero replacement
characters in UTF-8, no dangling relative `.md` links, pin numbers matching
`boards/m5stack-sticks3/interface.cpp`, and firmware behaviour confirmed on the device over the
serial CLI.

---

<div align="center">

**Lisans / License:** AGPL-3.0 · **Ana sayfa / Home:** [README.md](../README.md)

</div>
