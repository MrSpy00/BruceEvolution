# M5StickS3 Kontrol ve Menü Kullanım Rehberi

> **Rehberler:** [Donan?m](HARDWARE-AND-WIRING.md) ? [nRF24 ba?lant?s?](NRF24-WIRING.md) ? [Kontrol ve men?ler](CONTROLS-AND-MENUS.md) ? [Derleme/Flash/Kurtarma](BUILD-FLASH-RECOVERY.md) ? [Hata kayd?](BUGS-AND-OPTIMIZATIONS.md) ? [Kar??la?t?rma](COMPARISON.md) ? [Launcher katalo?u](LAUNCHER-CATALOG.md)


M5StickS3'te dokunmatik ekran veya döner kodlayıcı (encoder) yoktur. Tüm arayüz iki fiziksel tuşla yönetilir: ön yüzdeki **`SEL` (`G11`)** ve yan kenardaki **`DW` (`G12`)**. Bu rehber, BruceEvolution v0.2 ile tüm menüleri ve kısayolları takılmadan kullanman için hazırlandı.

### English summary

- `SEL` (`G11`): short press = Next; double/long press (>600 ms) = Select/Enter.
- `DW` (`G12`): short press = Previous; double/long press = `Esc`/Back/Cancel.
- The first press after the screen dims only wakes it; press again to act.
- `Config > System Config > Advanced > Toggle BLE API` starts the BLE CLI. Opening any BLE menu automatically turns the API off to protect the shared NimBLE stack; re-enable it afterwards.
- Serial CLI equivalents: `nav esc`, `nav next`, `nav sel`, `option <n>`, `options`, `info`, `free`, `evo_mem`.

---

## 1. İki Tuşlu (`SEL` + `DW`) Kontrol Haritası

| Fiziksel Tuş | Hareket | İşlev | Nerede Çalışır? |
| :--- | :--- | :--- | :--- |
| **`SEL` (Ön Yüz, `G11`)** | **Kısa Basış** | **İleri / Sonraki (`Next`)** | Ana menü, listeler, kaydırıcılar (brightness/volume), sanal klavye |
| **`SEL` (Ön Yüz, `G11`)** | **Çift Tık veya Uzun Basış (`>600 ms`)** | **Seç / Onayla (`Sel`)** | Menü öğesi açma, saldırı başlatma/durdurma, klavyede harf yazma |
| **`DW` (Yan Kenar, `G12`)** | **Kısa Basış** | **Geri / Önceki (`Prev`)** | Listede yukarı çıkma, carousel'de sola dönme |
| **`DW` (Yan Kenar, `G12`)** | **Çift Tık veya Uzun Basış (`>600 ms`)** | **İptal / Geri Çık (`Esc`)** | Alt menüden çıkış, çalışan saldırıyı/taramayı durdurma |

> **Önemli ipucu:** Ekran karardığında veya kapandığında bastığın **ilk tuş** sadece ekranı uyandırır, menüye tıklama göndermez. İlk basıştan sonra istediğin komutu ver.

### Özel Ekranlarda Tuş Kullanımı
- **Sanal Klavye (`keyboard`):** `SEL` kısa basış imleci sağa/sonraki karaktere taşır, `DW` kısa basış geriye alır. `SEL` uzun/çift tık seçili karakteri yazar; `OK` kutusuna gelip `SEL` uzun/çift tık yaptığında metin onaylanır. `DW` uzun/çift tık yazmayı iptal eder.
- **Parlaklık / Ses Kaydırıcıları:** `SEL` kısa basış değeri artırır, `DW` kısa basış azaltır. `SEL` uzun/çift tık kaydedip çıkar. `DW` uzun/çift tık (`Esc`) değişikliği **kaydetmeden** çıkar ve önceki parlaklığa döner.
- **Pin Ayar Menüleri (`Config > System Config > Advanced > Set Device pins`):** Bir pin satırı seçtiğinde açılan numara listesinde `Esc` **pini değiştirmez**, ayar menüsüne döner. Ayar menüsündeki `Esc` ise hiçbir şey kaydetmeden çıkar. Kaydetmek için `Save Config` satırını seç.
- **Saat / NTP (`Config > System Config > Clock`):** `Esc` NTP taraması başlatmaz. `Set Time Manually` seçildiğinde saat, dakika ve AM/PM adımlarının her biri `Esc` ile iptal edilebilir.
- **Uzun Süren Taramalar (BLE Spam, Packet Sniffer, GPS, LoRa):** BruceEvolution v0.2'de tüm döngüler 20 ms içinde `Esc` kontrolü yapacak şekilde düzeltildi. Çıkmak için `DW` tuşuna uzun bas (`~600 ms`) veya hızlıca çift tıkla.
- **Derin Uyku (Deep Sleep) Uyanışı:** Deep Sleep'ten cihazı uyandırmak için **`SEL` (`G11`)** tuşuna bas. (Stock sürümdeki yanlış `G39` uyandırma kilidi v0.2'de düzeltildi.)

> **v0.2 menü sözleşmesi:** Her menü ve alt menü `Esc` ile tek adımda kapanır. Hiçbir menü `Esc` sonrası kendini yeniden açmaz, hiçbir ayar `Esc` sonrası istemeden uygulanmaz. `FM`, `TV-B-Gone`, `Wifi Atks`, `Scan Hosts`, `NetCut`, `MouseJack`, `IR Read` ve `Wire Tools` dahil tüm eylem menüleri bu sözleşmeye uyar.

---

## 2. Ana Menü ve Modül Rehberi

Ana menü görünümünü `Config > Display & UI > Menu Layout` içinden **Carousel** (tek büyük ikon) veya **Grid** (çoklu ızgara) olarak değiştirebilirsin.

### WiFi
- **Connect to Wifi / Start WiFi AP:** Kayıtlı ağlara bağlanır veya `BruceNet` (`brucenet`) erişim noktası açar.
- **Wifi Atks:** Beacon Spam (rastgele, Rickroll veya dosyadan liste), Probe Flood, Deauth/Disassoc paketleri.
- **Evil Portal:** Özel HTML captive portal yayınlar, yakalanan verileri SD/LittleFS'e kaydeder.
- **NetCut / Scan Hosts / Responder / SOCKS4 Proxy:** Yerel ağ tarama, ARP spoofing tabanlı bağlantı kesme, LLMNR/NBT-NS yakalama.
- **Sniffer:** Ham 802.11 paket yakalama (`.pcap`).
- **Channel Analyzer / Jam Detect:** 2.4 GHz kanal doluluk grafiği ve deauth/jammer tespiti. (`SEL`/`DW` kısa basışları ile bekleme süresini ayarlayabilirsin.)
- **Brucegotchi:** Pwnagotchi uyumlu otomatik handshake yakalama ve `pwngrid` beacon yayını.
- **WiFite / WiFi Pass Recovery:** ESP32-S3'e özel WPS Pixie Dust / PIN tarayıcı ve yakalanan handshake'ler için çevrimdışı sözlük aracı.
- **Config:** AP kimlik bilgileri, MAC adresi değiştirme, gizli SSID tarama ve Evil Portal ayarları.

### BLE
- **BLE Scan / BLE Sniffer:** Yakındaki BLE cihazlarını, reklam paketlerini ve üretici verilerini (Apple Continuity, Samsung, FastPair) listeler.
- **BLE Spam:** Apple, Samsung, Android FastPair ve Microsoft SwiftPair pop-up saldırıları.
- **BLE Death Attack (v0.3):** Bağlantı düşürme / engelleme modülü. `Sweep` (nRF24 gerektirir, 2.4 GHz reklam kanallarında atlamalı taşıyıcı), `Link Drop` (tek hedef: bağlan → kısa tut → kes), `Flood` (tek hedefe seri bağlantı denemesi), `Mass` (tek taramada bulunan tüm cihazlara drop + flood), **`Block` (yeni:** çalışma süresi boyunca hedefin bağlantısını sürekli geri alır; nRF24 varsa taşıyıcı da açılır). Süre 10/20/30/60 s. `Esc` her an durdurur; rapor yalnızca ölçülen sonucu yazar ve `Block` için "Stops the moment you let go" uyarısını ekler.
- **BLE Suite:** Hedefli GATT analizi, FastPair/HFP/Ninebot modülleri (Death Attack artık burada değil, ana Bluetooth menüsünde).
- **Bad BLE / BLE Keyboard / Media Cmds / Presenter mode:** Telefon/bilgisayara Bluetooth klavye veya medya kumandası olarak bağlanıp DuckyScript çalıştırır.
- **iBeacon:** Özel UUID/Major/Minor yayını.

#### BLE API (`Config > System Config > Advanced > Toggle BLE API`)

BLE API, cihazı NimBLE üzerinden programlanabilir bir hedefe dönüştürür. Açıldığında USB konsolu **kapanmaz**: `TeeSerialDevice` çıktıyı hem USB'ye hem BLE'ye dağıtır, girişi veri olan taraftan okur.

- **Aç/Kapa:** Aynı öğeye her basışta güvenle açılıp kapanır (yeniden giriş korumalı). Heap her döngüde tam geri döner (`134 KB → 72 KB → 134 KB`), sızıntı yok.
- **Konsol:** Açıkken Serial CLI komutları hem USB'den hem BLE üzerinden çalışır; USB'den bağlıysan yanıtları iki tarafta da görürsün.
- **Kapatma:** `end()` sırası NimBLE'ı bozmadan yıkar — `advertising stop()` → `disconnect()` → servis `end()`leri → `deinit(true)`.
- **BLE menüleriyle çakışma:** Herhangi bir BLE menüsü (Bad BLE, BLE Keyboard, Ninebot, Presenter vb.) açılırken API otomatik kapatılır; aksi halde pil güncelleme görevi sökülmüş GATT belleğine yazıp panic verir. Menüden çıktıktan sonra API'yi yeniden açabilirsin.
- **Kurtarma:** USB seri portu hiç yanıt vermiyorsa cihazı yeniden başlat; API durumu `bruce.conf` içinde saklanmaz, açılışta kapalıdır.

### RF (Sub-GHz: CC1101 / M5 RF433)
- **Scan/copy:** Sabit veya taramalı frekansta OOK/ASK/FSK sinyal yakalar, analiz eder ve `.sub` olarak kaydeder.
- **ProtoPirate:** Araç anahtarı / TPMS ve gelişmiş rolling/fixed protokol çözücüleri (Kia, Ford, PSA, VAG, Renault, Schrader TPMS vb.).
- **Record RAW / Custom SubGhz:** Ham darbe kaydı ve manuel frekans/TE gönderimi.
- **Spectrum / RSSI Spectrum / SquareWave Spec / Spectogram:** Canlı RF spektrum ve SDR tarzı şelale (waterfall) grafiği.
- **Bruteforce / Jammer / Listen:** Sabit kodlu garaj/bariyer kaba kuvvet denemesi ve CC1101 taşıyıcı karıştırma.
- **Config:** İlk kullanımda `RF > Config > RF Module` altından **`CC1101`** seçmeyi unutma.

### NRF24 (Harici 2.4 GHz Modül)
- **Information:** Modül SPI bağlantısını ve `PA+LNA` algılamasını doğrular.
- **Spectrum:** 2.400–2.479 GHz arası 80 kanallı canlı spektrum ve şelale.
- **MouseJack:** Zafiyetli Logitech/Microsoft kablosuz dongle taraması ve havadan HID tuş enjeksiyonu.
- **NRF Jammer:** BLE, Wi-Fi, Bluetooth veya tüm 2.4 GHz kanallarında kanal süpürme. Ekranın `POWER:` satırı aktif güç profilini gösterir.
- **Power: Capacitor ok / No capacitor:** v0.2 ile gelen güç profili. Modülünü ilk kez açtığında cihaz bir kez sorar ve cevabı kaydeder. Kapasitörsüz modül için `No capacitor` seç; TX gücü ve hop hızı düşer ama cihaz brownout reset atmaz. Ayrıca modül TX sırasında düşerse jammer otomatik olarak radyoyu yeniden başlatır.
  - **Jammer çalışırken anlık değişim:** `Sel` tek basış = hop modu, `Sel` **hızlı çift basış** = güç profili. Menüden çıkmadan, saldırıyı durdurmadan değişir; ekrandaki `POWER:` satırı anında güncellenir.
- **Config pins:** `CSN=G8`, `CE=G1` ayarlıdır. (`Config` içindeki preset seçimi v0.2'de artık CC1101 pinlerini bozmaz.)
- **Ayrıntılı kablolama:** [NRF24-WIRING.md](NRF24-WIRING.md) — fiziksel pin dizilimi, pin 1 tespiti, kapasitör lehimleme.

### IR (Kızılötesi: Dahili TX=G46 / RX=G42)
- **TV-B-Gone:** EU ve NA veritabanlarıyla yakındaki TV/projektörleri tek tuşla kapatır.
- **Custom IR:** Kaydedilmiş `.ir` dosyalarını ve özel kumanda kodlarını gönderir.
- **IR Read:** Kumanda sinyallerini yakalar, protokolü çözer (NEC, RC5, Samsung, Sony vb.) veya RAW olarak kaydeder.
- **IR Jammer:** Seçili taşıyıcı frekansta sürekli IR paraziti üretir.
- **Config:** TX/RX pinleri ve tekrar sayısı (`Ir TX Repeats`). StickS3'te dahili IR LED için 5V boost otomatik açılır.

### RFID (Harici PN532 / RC522 / RFID2)
- **Read tag / Scan tags / Load file / Erase data:** Mifare Classic (1K/4K), Ultralight, NTAG, DESFire okuma, klonlama ve dump yükleme.
- **Read EMV:** Temassız banka kartlarından herkese açık APDU metadata okuma.
- **Read 125kHz:** Harici 125 kHz UART okuyucu desteği (`G44/G43` kullanır, PN532-SPI ile aynı anda kullanma).
- **Emulate NDEF / Write NDEF:** PN532 ile URL/metin etiketi yazma veya emülasyon.
- **Amiibolink / Chameleon / PN532 BLE / PN532 UART / SRIX Tool:** Harici NFC araçları ve emülatör köprüleri.

### Wire Tools
- **UART Terminal / I2C Bus / SPI Bus / JTAG Scanner / Multimeter:** Veri yolu tarama, ham okuma/yazma ve süreklilik testi. Ayarlar açıkken `DW` uzun/çift tık (`Esc`) tek adımda ana menüye döndürür. Güvenlik için dahili Flash/PSRAM, USB, ekran ve `sys_i2c` pinleri kilitlidir.

### Others
- **QRCodes:** `bruce.conf` içinde tanımlı QR kodları ekranda gösterir (Wi-Fi paylaşımı, linkler).
- **Megalodon (Shark):** Ses/görsel demo aracı.
- **Microphone (`Spectrum` / `Record`):** Dahili `ES8311` + MEMS mikrofonla canlı FFT spektrum analizi ve SD/LittleFS'e `.wav` ses kaydı.
- **BadUSB & HID:** USB-C kablosu üzerinden bilgisayara DuckyScript çalıştırır (`BadUSB`), canlı tuş gönderir (`USB Keyboard`), otomatik tıklayıcı (`USB Clicker`) veya FIDO `USB U2F` token olarak çalışır. (Türkçe hedef PC'ler için `Config > System Config > Advanced > BadUSB/BLE > Keyboard Layout > Turkish` seçebilirsin.)

### Files, Scripts, Connect, Clock, Config
- **Files:** SD Kart ve dahili LittleFS dosya yöneticisi, **WebUI** (Wi-Fi üzerinden tarayıcıdan dosya yükleme ve uzaktan ekran kontrolü), **Connect** (iki Bruce cihazı arasında ESP-NOW ile dosya/komut aktarımı) ve **Mass Storage** (USB-C üzerinden SD kartı flash bellek olarak bağlama).
- **Scripts:** SD veya LittleFS içindeki BruceJS (`.js` / `mquickjs`) betiklerini çalıştırır.
- **Clock:** Dijital saat ve zamanlayıcı (`Timer`).
- **Config:**
  - `Display & UI`: Parlaklık (**minimum %5**), Dim süresi (`0` = kapalı), Ekran yönü, Grid/Carousel modu, UI rengi ve `.json` temalar.
  - `LED Config` / `Audio Config`: Ses aç/kapa ve ses seviyesi.
  - `System Config`: `InstaBoot`, açılışta Wi-Fi, `Startup App`, gizlenecek menüler, saat/NTP, klavye dili (`QWERTY`/`AZERTY`/`QWERTZ`), pin kurulumu (`Advanced > Set Device pins`), `Dev Mode` (menüde sona 5 tur atarak açılır) ve `Factory Reset`.

---

## 3. Dikkat Edilmesi Gereken Ayar Tuzakları

1. **Parlaklık ve Dim Time:** v0.2'de parlaklık menüsü `%5` altına inmez (ekranı kör etme riski kalktı). `Dim Time` dolduğunda ekran arka ışığı gerçekten tamamen kapanır; uyandırmak için herhangi bir tuşa bir kez bas.
2. **LittleFS Alan Yönetimi:** Dahili LittleFS bölümü `3 MB`tır. Büyük ses kayıtları, `.pcap` dosyaları veya tema paketlerini SD karta al; LittleFS %95 dolduğunda WebUI veya dosya yöneticisinden temizlik yap.
3. **WebUI ve Radyo Çakışması:** WebUI açıkken Wi-Fi modüllerinden birini (örneğin Sniffer veya Evil Portal) başlatırsan WebUI otomatik durur ve RAM serbest bırakılır.
4. **Ağ/BLE/RF Değişikliği Sonrası:** `RF Module` veya `RFID Module` değiştirdikten sonra menü başlığında parantez içinde seçili modülün adını (`(CC1101)`, `(PN532-I2C)` vb.) görerek doğrula.

---

## 4. Serial CLI Hızlı Referans (`115200 baud`)

StickS3'ü USB-C ile bilgisayara bağlayıp herhangi bir seri terminalden (`115200 8N1`) aşağıdaki komutları doğrudan çalıştırabilirsin:

### Sistem ve Bellek Teşhisi
- `info` (veya `!`, `device_info`): Sürüm (`Bruce v0.2`), SDK sürümü, MAC adresi, Wi-Fi IP ve cihaz adını gösterir.
- `evo_mem`: BruceEvolution özel komutu. Anlık `FreeHeap`, `MaxAlloc`, `DMAFree`, `DMABlk` ve `FreePSRAM` değerlerini tek satırda basar.
- `evo_ble_scan [saniye]`: Ekransız BLE taraması. Her cihaz için çözümlenen etiket, MAC, adres tipi ve RSSI basar; isimsiz ilk birkaç cihaz için GATT `Device Name` / `Model` okumasını da raporlar.
- `evo_ble_death sweep|drop|flood|mass [saniye]`: BLE Death Attack'ı ekransız çalıştırır. `sweep` nRF24 gerektirir; diğerleri taze bir tarama yapıp hedef seçer ve `attempts / connected / drops / refused` sayaçlarını basar. Çıktı yalnızca ölçülen sonucu yazar (`effect observed` / `no measurable effect`).
- `evo_nrf [status|cap|nocap]`: nRF24 güç profilini okur veya ayarlar. `status` mevcut profili, PA seviyesini ve hop gecikmesini basar; `cap` tam güç (`PA_MAX`), `nocap` kapasitörsüz güvenli mod (`PA_LOW`, daha uzun bekleme, otomatik kurtarma). Menüdeki `NRF24 > Power` satırıyla aynı ayarı yazar.
- `free`: Toplam/boş heap ve PSRAM miktarını listeler.
- `uptime` / `date` / `i2c scan`: Çalışma süresi, saat ve dahili/harici I2C taraması.
- `help` (veya `?`): Tüm yerleşik CLI komutlarını yazdırır.

### Dosya Sistemi ve LittleFS Kurtarma
- `ls` (veya `storage list /`): Kök dizin veya belirtilen klasördeki dosyaları listeler.
- `storage free` / `storage stat <yol>`: Boş alan ve dosya bilgisi gösterir.
- `rm <yol>` (veya `storage remove <yol>`): LittleFS dolduğunda yer açmak için dosya siler.
- `cat <yol>` / `storage write <yol> <veri>` / `storage mkdir <yol>`: Dosya okuma, yazma ve klasör oluşturma.

### Uzaktan Kontrol, Ayarlar ve Güç
- `nav <next|prev|sel|esc|up|down|nextpage|prevpage>`: Menüleri seri porttan kontrol eder.
- `options` / `options <index>`: Aktif menüdeki seçenekleri numaralı listeler veya çalıştırır.
- `display start|stop|status|info`: Ekran akışını seri porta açar/kapatır.
- `webui`: WebUI sunucusunu başlatır.
- `wifi on|off` / `wifi add "SSID" "Şifre"`: Wi-Fi bağlar veya kaydeder.
- `settings` / `settings <alan> [değer]`: `bruce.conf` ayarlarını JSON olarak döker veya değiştirir.
- `factory_reset`: Tüm ayarları sıfırlar ve cihazı yeniden başlatır.
- `power off|reboot|sleep` (veya `reboot`, `poweroff`, `sleep`): Güç yönetimi.
