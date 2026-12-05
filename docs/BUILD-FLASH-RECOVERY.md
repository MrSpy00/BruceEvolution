# Derleme, Flash ve Kurtarma Rehberi (BruceEvolution)

> **Rehberler:** [Donan?m](HARDWARE-AND-WIRING.md) ? [nRF24 ba?lant?s?](NRF24-WIRING.md) ? [Kontrol ve men?ler](CONTROLS-AND-MENUS.md) ? [Derleme/Flash/Kurtarma](BUILD-FLASH-RECOVERY.md) ? [Hata kayd?](BUGS-AND-OPTIMIZATIONS.md) ? [Kar??la?t?rma](COMPARISON.md) ? [Launcher katalo?u](LAUNCHER-CATALOG.md)


Bu rehber, **M5StickS3** (`ESP32-S3-PICO-1-N8R8`, 8 MB Flash, 8 MB Octal PSRAM) için BruceEvolution kaynak kodunu sıfırdan derlemeyi, tek parça `.bin` üretmeyi, `esptool` ile güvenli şekilde flashlamayı ve olası bir kilitlenme durumunda cihazı kurtarmayı adım adım açıklar.

### English summary

- Profiles: `m5stack-sticks3-evolution` (full `0.1`), `m5stack-sticks3-evolution-lite` (`LITE_VERSION=1`, fits the M5Launcher `bruce1` slot) and `m5stack-sticks3` (stock reference, not released).
- Build: `git clone --recursive`, `pio run -e <env> -t build-firmware`; output `Bruce-<env>.bin` is flashed at `0x0`.
- Flash the downloaded release with `esptool --chip esp32s3 -p <PORT> write-flash 0x0 BruceEvolution-v0.2-m5stack-sticks3.bin`; verify with `verify-flash` and the SHA-256 sums.
- Recovery: keep an 8 MB full-flash backup, use `erase-flash` for a clean install, and reflash the backup or the official image if the device stops booting.

---

## 1. Derleme Ortamları ve Hedefler

`boards/m5stack-sticks3/m5stack-sticks3.ini` içinde 3 ayrı PlatformIO hedefi tanımlıdır:

| PlatformIO Ortamı (`-e`) | Açıklama | Ne Zaman Kullanılır? |
| :--- | :--- | :--- |
| **`m5stack-sticks3-evolution`** | **Ana sürüm (`0.1`).** Tüm modüller açık (WiFi, NimBLE, CC1101, nRF24, IR, WebUI, BadUSB, ESP-NOW, GPS, `mquickjs`, ES8311 ses/mikrofon, NFC/RFID, WireGuard, LibSSH), log yükü kapalı (`CORE_DEBUG_LEVEL=0`), bölüm ölü kod temizliği (`-ffunction-sections -fdata-sections`) ve tüm Evolution kararlılık yamaları etkin. | Doğrudan USB-C üzerinden tam flash kurulumu için birincil tercih. |
| **`m5stack-sticks3-evolution-lite`** | **Hafif sürüm (`0.1`).** `LITE_VERSION=1` ve `[env_light]` kütüphane seti ile derlenir; ikili dosya boyutu M5Launcher `bruce1` (`4.125 MiB`) yuvasına sığacak kadar küçüktür. | M5Launcher çoklu-boot kurulumunda veya minimum dahili RAM tüketimi istendiğinde. |
| **`m5stack-sticks3`** | **Stok Bruce v1.17 tabanı.** Hiçbir Evolution yaması veya markalaması içermez. | Karşılaştırma ve geri dönüş (fallback) referansı olarak. |

---

## 2. Sıfırdan Derleme Adımları (Windows / Linux / macOS)

### Ön Gereksinimler
- **Git** (alt modüllerle birlikte klonlamak için)
- **Python 3.10+** ve **PlatformIO Core** (`pio`)
- **Host C derleyicisi (`gcc`):** `mquickjs` (`gen_mqjs_headers.py`) başlıklarını derlemek için gereklidir. Linux/macOS'ta sistem `gcc` yeterlidir; Windows'ta MSYS2 MinGW64 (`gcc.exe` PATH'te) gerekir.

### Klonlama ve Alt Modüller
Bruce alt modüller olmadan pre-build aşamasında hata verir, bu yüzden `--recursive` şarttır:

```bash
git clone --recursive https://github.com/MrSpy00/BruceEvolution.git
cd BruceEvolution
```

Eğer repoyu alt modülsüz klonladıysan:

```bash
git submodule update --init --recursive
```

### Windows'a Özel Kritik Ayarlar
1. **Uzun Yol Desteği (`LongPathsEnabled`):** ESP32-S3 Arduino çekirdeği ve bileşenleri çok derin dosya yolları oluşturur; Windows'ta `Unknown archive type` veya dosya bulunamadı hatası almamak için yönetici PowerShell üzerinden uzun yolları aç:
   ```powershell
   New-ItemProperty -Path "HKLM:\SYSTEM\CurrentControlSet\Control\FileSystem" -Name "LongPathsEnabled" -Value 1 -PropertyType DWORD -Force
   ```
2. **`PLATFORMIO_CORE_DIR` Taşıma (İsteğe Bağlı):** PlatformIO paketlerinin kullanıcı ev dizinini doldurmaması için ortam değişkeni tanımlayabilirsin (klasör yolunda boşluk ve Türkçe karakter kullanma):
   ```powershell
   [Environment]::SetEnvironmentVariable("PLATFORMIO_CORE_DIR", "D:\PlatformIO", "User")
   ```
3. **Alternatif (Docker Plan B):** Yerel `gcc` / `mquickjs` veya Windows yol sınırlarıyla uğraşmak istemiyorsan, resmi Ubuntu tabanlı bir `platformio/platformio-core` veya Python+MinGW konteyneri içinde aynı `pio run` komutlarını doğrudan çalıştırabilirsin.

### Tek Parça Flashlanabilir `.bin` Üretimi
Standart `pio run` komutu sadece uygulama (`firmware.bin`) üretir. Bootloader, partition tablosu ve uygulamayı **`0x0` ofsetine tek parça halinde** birleştirmek için **`-t build-firmware`** hedefini kullan:

```bash
# Ana BruceEvolution sürümü (tam özellik)
pio run -e m5stack-sticks3-evolution -t build-firmware

# M5Launcher uyumlu hafif sürüm
pio run -e m5stack-sticks3-evolution-lite -t build-firmware

# Stok referans sürümü
pio run -e m5stack-sticks3 -t build-firmware
```

Derleme bittiğinde proje kök dizininde `Bruce-m5stack-sticks3-evolution.bin` (ve `-lite.bin`) oluşur.

---

## 3. `esptool` ile Yedekleme, Silme ve Flashlama

M5StickS3 dahili USB-C portu ESP32-S3'ün doğal **USB-Serial/JTAG** denetleyicisini kullanır. Aşağıdaki komutlarda `<PORT>` yerine kendi seri portunu yaz (Windows'ta `COM10`, Linux'ta `/dev/ttyACM0`, macOS'ta `/dev/cu.usbmodem*`).

### Adım 1: 8 MB Tam Fabrika / Mevcut Flash Yedeği Alma
Herhangi bir flash işleminden önce cihazdaki 8 MB içeriğin tamamını (`0x0` - `0x800000`) yedekle:

```bash
esptool --chip esp32s3 --port <PORT> --baud 921600 read-flash 0x0 0x800000 sticks3-backup-8mb.bin
```

> **USB-Serial/JTAG ZLP (64-bayt paket) uyarısı:** Windows veya bazı USB hub'larda `921600` baud hızında `read-flash` işlemi 64 baytlık USB paket hizalaması (Zero-Length Packet) yüzünden ortada duraksayabilir veya zaman aşımına düşebilir. Böyle bir durumda hızı düşürüp doğrudan anakart USB portuna tak:
> ```bash
> esptool --chip esp32s3 --port <PORT> --baud 460800 read-flash 0x0 0x800000 sticks3-backup-8mb.bin
> ```

### Adım 2: Tam Flash Silme (`erase-flash`)
**Özellikle cihazda daha önce M5Launcher veya farklı bir partition tablosu varsa `write-flash` öncesinde mutlaka tam silme yap.**

Neden? StickS3'ün `custom_8Mb.csv` bölüm tablosunda `coredump` alanı `0x7F0000` (64 KiB) adresindedir. M5Launcher gibi önceki yazılımlar ise LittleFS (`0x590000..0x800000`) verisini flash sonuna yazar. Tam silme yapmadan sadece `0x0..0x480000` bölgesini yazarsan `0x7F0000` adresinde eski veri kalır ve cihaz her açılışta `E esp_core_dump_flash: Incorrect size of core dump image: 1` hatası verip gerçek çökme dökümlerini kaydedemez.

```bash
esptool --chip esp32s3 --port <PORT> erase-flash
```

*(Sadece coredump kalıntısını temizlemek istersen: `esptool --chip esp32s3 --port <PORT> erase-region 0x7F0000 0x10000`)*

### Adım 3: Yazma, Doğrulama ve Başlatma
Tek parça `Bruce-m5stack-sticks3-evolution.bin` dosyasını `0x0` adresine yaz, SHA/CRC doğrulaması yap ve StickS3'ü başlat:

```bash
esptool --chip esp32s3 --port <PORT> --baud 921600 --after watchdog-reset write-flash --flash-mode dio --flash-freq 80m --flash-size 8MB 0x0 Bruce-m5stack-sticks3-evolution.bin
```

Yazılan içeriği flash'tan geri okuyup doğrulamak için:

```bash
esptool --chip esp32s3 --port <PORT> verify-flash 0x0 Bruce-m5stack-sticks3-evolution.bin
```

> **StickS3 yeniden başlatma notu:** ESP32-S3 USB-Serial/JTAG bağlantısında klasik `hard-reset` bazı durumlarda cihazı bootloader'da tutabilir. `--after watchdog-reset` (veya işlem sonrası `esptool --chip esp32s3 --port <PORT> --after watchdog-reset run`) komutu kartı güvenle uygulamaya geçirir.

Alternatif olarak doğrudan PlatformIO üzerinden yüklemek istersen:

```bash
pio run -e m5stack-sticks3-evolution -t upload --upload-port <PORT>
```

---

## 4. Kurtarma Senaryoları (Recovery Playbook)

### Durum A: Cihaz Bootloader Moduna Girmiyor
1. USB-C kablosunun sadece şarj değil **veri aktarımlı** olduğundan emin ol.
2. Cihazı kapat, ön/yan Boot (`G0`) veya güç tuş kombinasyonuyla ROM bootloader'ı zorla: StickS3'ü USB'ye takarken arka/yan sıfırlama veya `Boot (G0)` hattını aktif edecek şekilde USB'yi bağla (ya da cihaz açıkken seri port açılabiliyorsa `1200 baud` dokunuşu DTR/RTS ile bootloader tetikler).
3. Aygıt Yöneticisi'nde `USB JTAG/serial debug unit` göründüğü anda `esptool` komutunu çalıştır.

### Durum B: LittleFS Doldu ve Cihaz Açılışta Takılıyor
- **BruceEvolution v0.2'de:** LittleFS'te `<4096 B` boş yer kalsa bile sistem seri CLI'ı kilitlenmeden önce başlatır. USB üzerinden `115200 baud` seri terminal açıp şu komutlarla alan açabilirsin:
  ```text
  ls
  storage free
  rm /littlefs/<buyuk_dosya>
  reboot
  ```
- **Stok Bruce veya eski sürümlerde kilitlendiysen:** Cihazı yeniden flashlamak zorunda değilsin! `custom_8Mb.csv` tablosuna göre `spiffs` (LittleFS) bölümü `0x4F0000` adresinde `0x300000` (3 MB) boyutundadır.
  1. Verilerini yedeklemek için bölümü çek:
     ```bash
     esptool --chip esp32s3 --port <PORT> read-flash 0x4F0000 0x300000 littlefs_dump.bin
     ```
  2. Python `littlefs-python` aracıyla içindeki `bruce.conf`, kayıtlar veya scriptleri bilgisayara çıkar.
  3. Sadece LittleFS bölümünü temizleyip sistemi aç:
     ```bash
     esptool --chip esp32s3 --port <PORT> erase-region 0x4F0000 0x300000
     ```

### Durum C: M5Launcher / Fabrika Yedeğine Dönüş
Aldığın 8 MB tam yedeği bire bir geri yüklemek için:

```bash
esptool --chip esp32s3 --port <PORT> erase-flash
esptool --chip esp32s3 --port <PORT> --baud 921600 --after watchdog-reset write-flash 0x0 sticks3-backup-8mb.bin
```

### Durum D: Tarayıcı Üzerinden Hızlı Kurtarma (Web Flasher)
Bilgisayarında `esptool` veya `pio` kurulu değilse Chrome/Edge/Brave üzerinden:

**BruceEvolution (önerilen) — her zaman en son sürüm, tek tık:**
`https://www.everythinghub.com.tr/tools/aegisflasher?flash=https%3A%2F%2Fgithub.com%2FMrSpy00%2FBruceEvolution%2Freleases%2Flatest%2Fdownload%2FBruceEvolution-m5stack-sticks3.bin&offset=0x0&erase=1`

- Katalog kartı GitHub Releases API (`MrSpy00/BruceEvolution`) ile **en son sürüm etiketini ve ikilileri otomatik senkronize eder**; URL ayrıca doğrudan `releases/latest/download/...` fallback'ini kullanır.
- `offset=0x0` (birleşik fabrika imajı) ve `erase=1` (8 MB tam silme) hazır gelir. Ardışık flaşlamalarda bootloader otomatik yeniden senkronize edilir; ESP32-S3 eFuse incelemesi (`EFUSE_RD_REPEAT_DATA*`) ve satır-tamponlu Seri Monitör (`115200` baud) doğrudan tarayıcıda çalışır.
- `Bağlan` → portu seç → `Flaşlamayı Başlat`. Sonrasında `Seri Monitör` sekmesinden `115200` baud ile açılış logunu izleyebilirsin.
- Hafif sürüm: [Lite bağlantısı](https://www.everythinghub.com.tr/tools/aegisflasher?flash=https%3A%2F%2Fgithub.com%2FMrSpy00%2FBruceEvolution%2Freleases%2Flatest%2Fdownload%2FBruceEvolution-m5stack-sticks3-lite.bin&offset=0x0&erase=1) — yalnızca dosya adı değişir, akış aynıdır.

**Resmi Bruce (başka kartlar için):** `https://bruce.computer/flasher` — hedef olarak **M5StickS3** seç, **Erase Flash** kutucuğunu işaretle ve kurulumu tamamla.
