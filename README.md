<div align="center">

<img src="docs/assets/bruceevolution-banner.png" alt="BruceEvolution — M5StickS3 ESP32-S3 firmware" width="100%">

**M5StickS3 (ESP32-S3-PICO-1-N8R8) için kararlı, tam özellikli ve kaynak koddan derlenen Bruce Firmware dağıtımı**

[![Release: v0.4](https://img.shields.io/badge/Release-v0.4-brightgreen.svg)](https://github.com/MrSpy00/BruceEvolution/releases/latest)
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
| [docs/BUGS-AND-OPTIMIZATIONS.md](docs/BUGS-AND-OPTIMIZATIONS.md) | `v0.1`–`v0.4` kök nedenli hata düzeltmeleri, P0/P1/P2 kararlılık yamaları, BLE spam ölçümü, bellek kazanımları ve SHA-256 tablosu |
| [docs/COMPARISON.md](docs/COMPARISON.md) | BruceEvolution vs resmi Bruce 1.17 vs Apead 1.16.1: boyut, RAM, boot, menü gecikmesi, kararlılık ve özellik karşılaştırması (TR/EN) |
| [docs/LAUNCHER-CATALOG.md](docs/LAUNCHER-CATALOG.md) | M5Launcher kataloğuna (`catalog.html`) ekleme: LauncherHub kaydı, `merged` format, cover görseli, kime ulaşılır, sürüm güncelleme |
| [tools/README.md](tools/README.md) | Cihazı seri porttan süren test araçları: CLI köprüsü, menü sürücüsü, BLE alıcı/doğrulama, menü taraması, flash yedeği |
| [NOTICE.md](NOTICE.md) | Upstream Bruce atfı, AGPL yükümlülükleri ve 1.17'ye göre yapılan değişikliklerin özeti |

---

<a id="turkce"></a>

## <img src="docs/assets/flag-tr.svg" width="22" height="15" alt="Türkçe" /> Türkçe Dokümantasyon

### 1. Proje Hakkında ve Kaynak Kod Yaklaşımı

**BruceEvolution**, [BruceDevices/firmware](https://github.com/BruceDevices/firmware) **v1.17** kararlı sürümü temel alınarak **M5StickS3** donanımı için geliştirilmiş, StickS3'e özel donanım/kararlılık yamaları ve bellek telemetrisi eklenmiş özel bir firmware dağıtımıdır. Resmi **AGPL-3.0** lisansı korunmuştur.

M5Launcher kataloğundaki `Apead` kaydı (`Bruce 1.16.1-m5stack-sticks3`) upstream **1.16.1** sürüm notlarını ve resmi `Bruce-m5stack-sticks3.bin` dosya adını taşır; indirme captcha ile korunduğu için ikili byte düzeyinde doğrulanmamıştır. BruceEvolution, hazır bir 1.16.1 imajını yamamak yerine doğrudan resmi **v1.17** kaynak kodundan derlenir; bu sayede en güncel radyo/protokol düzeltmeleri, derleme zamanı bayrak kontrolü, temiz yama yönetimi ve modüler geliştirme esnekliği korunur.

### 2. BruceEvolution v0.4 Özellikleri ve Düzeltmeleri

Stok `[env:m5stack-sticks3]` ortamı karşılaştırma referansı olarak tamamen dokunulmadan korunur; tüm BruceEvolution iyileştirmeleri `#ifdef BRUCE_EVOLUTION` koruması, StickS3 kararlılık düzeltmeleri ve seçici `dev` dalı yamaları ile uygulanır (tam liste için [BUGS-AND-OPTIMIZATIONS.md](docs/BUGS-AND-OPTIMIZATIONS.md)):

- **v0.4 — BLE Spam gerçekten paket gönderiyor, nRF24 dürüst teşhis:**
  - **Asıl "BLE Spam çalışmıyor" nedeni:** reklam aralığı (`setMinInterval`) dwell süresine **eşit** ayarlanıyordu (40 ms dwell'e 40 ms interval). Host, tek bir advertising event tamamlanmadan `stop()` ediliyordu; UI yine de her döngü turunu "gönderildi" sayıyordu. Aralık artık BLE tabanına sabit (`0x20` = 20 ms), dwell süresi kaç event çıkacağını belirler.
  - **İlk paket gerçek donanım MAC'i ile gidiyordu:** init yalnızca `esp_iface_mac_addr_set()` çağırıyordu; NimBLE'ın kendi random adresi ve `own-addr-type` hiç set edilmiyordu. Artık tüm adres değişimleri tek yardımcıdan (`bleSpamSetMac`) geçiyor.
  - **Geçersiz random adres:** random-static bitleri little-endian adresin **yanlış ucuna** yazılıyordu (`addr_le[0]` yerine `[5]`); `generateRandomMac()` ayrıca BLE için anlamsız IEEE U/L bitini set ediyordu. İkisi de `ble_hs_id_set_rnd()`'in reddettiği adres üretiyordu.
  - **iBeacon MAC zehirlemesi:** `esp_iface_mac_addr_set()` çipin RAM'deki MAC tablosunu yazıyor ve controller bunu init'te okuyor; iBeacon sonrası **tüm** BLE oturumları (BLE Send, tarama) rastgele MAC ile açılıyordu. iBeacon artık aynı kapsamlı yardımcıyı kullanıyor ve reddedilen `start()` için sahte "beaconing" göstermiyor.
  - **Doğrulama (cihazda):** 8 saldırı tipi × 50 paket, **0 reddedilen start**, her paket farklı ve geçerli static-random MAC (`F5`, `D4`, `D2`, `D8`, `F9`, `C9`, `CA`, `C8` — hepsi üst 2 bit `11`). Sonrasında BLE tarama ve GATT isim çözümleme çalışmaya devam ediyor.
  - **Çökme düzeltmeleri (denetim):** `executeRapidConnection()` 20 tur boyunca stack'i deinit ederken çağıranın azat edilmiş client'ına ait characteristic pointer'ını kullanıyordu (use-after-free); `jamAndConnect()` da aynı desendeydi. `cleanupAllClients()` host yok olduktan sonra ölü pointer'lara dokunmuyor; `stopBLEStack()` global `pBLEScan`'i dangling bırakmıyor; "… and more devices" satırı boş `std::function` ile cihazı `abort()` ettiriyordu.
  - **nRF24 — kök neden donanım:** `evo_nrf diag` artık MISO boşta seviyesini gerçekten ölçüyor (`pinMode` öncesi okuma her zaman 0 dönüyordu). Ölçüm: pull-up ile `1`, tüm registerlar `0xFF` → modül SPI'ye cevap vermiyor. Yazılım tarafında kalan gerçek hatalar düzeltildi: sibling CS parkı PN532 CS'yi (`G43`) çıkış yapıp UART TX'i kalıcı olarak koparıyordu; MouseJack/JS `PA_MAX` ile no-capacitor profilini atlıyordu; spectrum taramalar arası CE'yi HIGH bırakıyordu; `validateSpiPins()` argümanı değerle aldığı için hiçbir şeyi doğrulamıyordu.
  - **v0.4 (düzeltme turu 3) — payload havada, ama alıcılar atıyordu:**
    - **Asıl kök neden — yanlış PDU tipi.** NimBLE peripheral rolü derliyken varsayılan olarak **ADV_IND (connectable)** reklam verir. ADV_IND'de Bluetooth spec'i **Flags AD** elemanını zorunlu kılar; Apple/Android payload'ı 31 baytın tamamını doldurduğu için Flags'e yer kalmaz ve tarayıcı paketi **bozuk sayıp atar**. Ayrıca bir telefon bağlanırsa controller advertising'i tamamen durdurur. `setConnectableMode(NON)` tek başına yetmez: NimBLE `(conn=NON, disc=GEN)` kombinasyonunu **ADV_SCAN_IND**'e eşler, o da hâlâ Flags ister. İkisi birlikte NON olmalı → gerçek `ADV_NONCONN_IND`.
    - **TX gücü hiç uygulanmıyordu.** `esp_ble_tx_power_set(ADV)` ESP32-S3'te `0xFF` döndürüyor (enhanced tx power rework'ü bu hedefte setter'ı da bozmuş). Ölçüm: `tx_level=-1`, havada **-63 dBm**. `esp_ble_tx_power_set_enhanced()`'a geçildi; okunan değer artık `11` = P9 (+9 dBm, S3'ün donanım maksimumu).
    - **Dwell ölçümü (havadan, ikinci radyo):** 5 s'de yakalanan Apple reklamı — `adv_ms=5` → **153**, `12` → 18, `20` → 21, `40` → 1. Controller ilk event'i hemen gönderdiği için bir interval'in altındaki dwell en iyisi; 12 ms ve üstü sadece aynı adresi tekrar gönderiyor.
    - **Kanıt:** spam'e bağlanma denemesi **reddedildi** → PDU gerçekten non-connectable. 5 s'de 153 reklam, 173/176 geçerli static-random MAC.
    - **Death Attack yalanları düzeltildi:** nRF24 kanal tablosu `{37,38,39}` idi → RF24 kanal *n* = 2400+*n* MHz olduğu için carrier **2437-2439 MHz**'de kalıyor, BLE reklam kanallarına (2402/2426/2480) hiç dokunmuyordu; doğrusu `{2, 26, 80}`. `sweepBursts` duvar saatini sayıyordu (nRF24 yokken bile yeşil); artık gerçek taşıyıcı durumu şart. BLOCK `holdMs=0` geçiriyordu ama "Held the link for Ns" yazıyordu; FLOOD hiç link tutmazken "held" diyordu.
    - **Yapısal gerçek açıkça yazılı:** standart BLE, başka bir cihazın sahip olduğu bağlantıyı koparamaz; tek gerçek yol jamming (nRF24). LINK_DROP/BLOCK bu yüzden "connection hogging" yapar ve ekran **"Own links only, not other devices'"** der.
    - **Aynı turda:** FastPair popup çift sarma (Android'in Fast Pair ayrıştırıcısı hiç görmüyordu), `generateRandomMac()` yanlış bit deseni, `stopBLEStack()` use-after-free, `disPlayBLESend()` sahte bağlantı, BLE Suite 31-bayt taşması, `advertisingSpam` sayacı, iBeacon MAC zehirlemesi.
  - **v0.4 (düzeltme turu 2) — Spam gerçekten 4 kat hızlandı ve saat ilk kareden çalışıyor:**
    - **Hız düzeltmesini iptal eden iki konfig hatası:** `bleSpamSaveConfig()` `tx_init = 1` yazarken `bleSpamLoadConfig()` `>= 2` bekliyordu, yani her kayıt "ilk açılış" gibi görünüp kullanıcının `adv_ms` değerini çöpe atıyordu. Ayrıca `gap_ms` meşru olarak 0 olabilirken yükleyici en az 1'e kırpıyordu; kaydedilmiş her koşu sessizce paket başına +1 ms kazanıyordu (200 → 167 pkt/s). İkisi de düzeltildi; şema sürümü 3'e çıkarılarak NVS'te eski 40 ms dwell tutan cihazlar bir kez yeniden tohumlanır.
    - **Dwell artık gerçek ayar (cihazda ölçüm):** `adv_ms` 2 → 334 pkt/s, 5 (varsayılan) → **200 pkt/s**, 10 → 100, 20 → 50. Reklam aralığı 20 ms BLE tabanında sabit: controller `adv_start()` döner dönmez ilk event'i çıkarır.
    - **Havadan (OTA) doğrulama — ilk kez ölçüldü:** sayaç artışı "paket havaya çıktı" demek değildir. İkinci bir radyoyla (`tools/ota_spam_check.py`) yapılan ölçüm: baseline **12** → spam **587** paket (**48.9×**), 193 farklı adres. Havada yakalanan payload: `4C 00 07 19 07 0E 20` (`07` = yeni cihaz, `0E20` = AirPods Pro).
    - **Saat `--:--` takılı kalıyordu:** `init_clock()` RTC'siz kartta `clock_set = false` bırakıyor, bu bayrağı yalnızca `restorePersistedClock()` açabiliyordu; hiç senkronize olmamış cihazda NVS boş olduğu için saat sonsuza kadar boş kalıyordu. Artık derleme zamanından makul bir başlangıç tohumlanır; NVS'te daha yeni bir değer varsa o kazanır, NTP/GPS sonradan düzeltir.
    - **nRF24 teşhisi yalan söylüyordu:** eski tanı `digitalRead()`'i pin modu atanmadan çağırıyordu (her zaman 0) ve tek başına pull-up "modül yok" ile "sağlıklı boşta hat" arasında ayrım yapamaz. Pull-down okuması ve CS/CE seviyeleri eklendi. Gerçek tablo: `misoPullup=1 misoPulldn=0 ST=0x00 CS=1 CE=0` → MISO sürülmüyor **ve besleme yok** (GND bağlı, 3V3 değil). Yazılım kök neden değildir.
  - **nRF24 güvenlik notu:** `EXT_5V` (HAT2 pin 3) **asla** modüle bağlanmamalı — nRF24 3.3 V'tur ve 5 V'ta yanar. Teşhis komutu bu hattın durumunu raporlar ama **değiştirmez**; besleme `3V3` (pin 13) üzerinden yapılır.
  - **İsimsiz MAC sorununun kök nedeni:** `bleScanDevices()` isimsiz cihaza `name = MAC` yazıyordu; GATT geçişi "isim == adres" kontrolüyle bunları **zaten çözülmüş** sayıp atlıyordu. Bu yüzden aynı cihaz bir taramada isimli, diğerinde çıplak MAC görünüyordu. Artık boş string = "kimlik yok" ve GATT adayı olur.
  - **Sınıf etiketi ≠ ürün adı:** `bleAdvertisementLabel(dev, false)` artık `Windows Device`, `Apple Device`, `Audio`, `Headset` gibi etiketleri **döndürmez**; bunlar gerçek isim sanılıp GATT okumasını engelliyordu. Yeni `bleLabelIsGeneric()` bu etiketleri ayırt eder; ekranda `[MAC son 2 oktet]` ile gösterilir.
  - **Tarama kapsamı ve hızı:** GATT aday limiti 8 → 16; bağlanmayı reddeden veya kimlik vermeyen cihazlar 120 s negatif önbelleğe alınır. **Ölçüm: 8 s tarama 28 s → 10 s, görünen cihaz 4-5 → 7.**
  - **Canlı sayaç:** Saniye tabanlı geri sayım donmuş görünüyordu; artık 100 ms'de bir `Scanning 7.3s left — N found` biçiminde ondalıklı güncellenir.
  - **Sahte başarılar kaldırıldı:** Yalnızca yorum/DELAY içeren DuckyScript "executed" demiyor (`No key commands in script`); DoS connection flood hedefin tek bağlantı kabul etmesini başarı saymıyor (kabul/red sayıları raporlanır); ad spam uydurma paket sayısı yerine ad cycle sayar.
  - **Saat / UTC dürüstlüğü:** RTC'siz kartta açılışta yazılan sabit tarih ve `clock_set = true` kaldırıldı — durum çubuğu ve CLI artık uydurma saat göstermez (`clock`/`date` → `Clock not set`). "Set Time Manually" gün/ayı 20 Haziran'a sabitliyordu, artık bugünü korur. DST anahtarı önce deterministik ±3600 s kaydırır, sonra NTP mutlak zamanı yazar (çift kayma yok). İlk NTP senkronu anında NVS'e yazılır.
  - **Sol üst köşe tekrar saat:** Saat yokken durum çubuğu `BRUCE 0.3` yazıyordu; o alan artık saat alanı ve saat yokken `--:--` gösterir (sürüm bilgisi Config/About'ta). Ayrıca otomatik NTP açık ve kayıtlı WiFi ağı varsa açılışta bir kez bağlanıp saati NTP'den alır; kayıtlı ağ yoksa denemez (`wifi add "SSID" "şifre"` ile eklenir).
  - **BLE Spam gerçekten havada:** Paket başına MAC değişimi geri getirildi (Flipper modeli: durdur → adres değiştir → başlat). Önceki "tek adresten sürekli yayın" iOS/Android tarafından ~1 s içinde yok sayıldığı için popup çıkmıyordu. `adv_ms` varsayılanı 5 ms → 40 ms (BLE 20 ms tabanının altındaki değerle hiç paket çıkmıyordu), NVS'teki eski değer tek seferlik yenilendi. Ölçüm: 5 s'de 84 paket, her biri farklı MAC.
  - **`display dump` paniği:** 8 KiB'lık tampon `serialcmds` görev yığınında olduğu için komut `Guru Meditation Error: Cache error` ile çöküyordu; heap'e taşındı ve boyut sınırlandı.
  - **BLE Death `BLOCK` modu (yeni):** Çalışma süresi boyunca hedefin bağlantısını sürekli geri alır (nRF24 varsa taşıyıcı destekli), rapor "Kept the link down for Ns" der ve **"Stops the moment you let go"** uyarısını ekler. Ana `Bluetooth > BLE Death Attack` girişinde (BLE Suite içinde değil).
  - **nRF24 dürüst teşhis:** `isNRF24Available()` her çağrıda `isChipConnected()` kontrolü yapar (oturum ortasında düşen modül ACTIVE görünmez) ve güç profilini (`nrf24PowerLevel()`) kullanır. `isPVariant()` yalnızca çip yanıt veriyorsa raporlanır (ölü MISO'da iki `0x00` FEATURE okuması eşit çıkıp yanlışlıkla `yes` diyordu). MISO pull-up testi 20 µs → 3 ms.
  - **nRF24 ölçülen durum (COM10):** `misoIn=0 misoPullup=0` (3 ms pull-up ile bile LOW), tüm registerlar `0x00`, `nrf_start=FAIL isChipConnected=no isPVariant=n/a`. Modül **gerçekten algılanmıyor**; bu yazılım değil **kablolama/besleme** sorunudur (3V3, GND, 2×4 pin sırası).
- **v0.2 — BLE doğruluk ve yeni saldırı modülü:**
  - **BLE Death Attack (yeni):** Bluetooth menüsünde tek tuşla erişilen bağımsız modül. `Sweep` (nRF24 ile 37/38/39 reklam kanallarında atlamalı taşıyıcı), `Link Drop` (bağlan → 120 ms tut → düşür), `Flood` (seri bağlantı denemesi) ve `Mass` (taramadaki tüm cihazlara drop + flood). Süre 10/20/30/60 s seçilebilir; rapor yalnızca radyonun gerçekten yaptığını yazar. Seri CLI: `evo_ble_death sweep|drop|flood|mass [saniye]`.
  - **Tarama kapsamı (kök neden):** Eski kod aktif + pasif iki ayrı `getResults(duration, false)` çağrısı yapıyordu; NimBLE 2.5.1'de bu çağrı her seferinde `clearResults()` çalıştırdığı için ikinci tarama birincinin tüm sonuçlarını siliyordu. Tek kesintisiz aktif taramaya geçildi, `setMaxResults(0xFF)` ve `SCAN_INT=100` / `SCAN_WINDOW=99` duty cycle uygulandı. Ölçüm: aynı odada 2–3 cihazdan **5–6 cihaza**.
  - **Canlı tarama sayacı:** `Scanning 4s left — 7 found` biçiminde 200 ms'de bir güncellenen geri sayım; cihaz sayısı tarama sürerken canlı artar.
  - **İsim / MAC tutarlılığı ve oturum önbelleği:** `ScannerData` anlık görüntü önbelleği `dataVersion` ile doğrulanıyor; `ble_names.cpp` genişletilmiş üretici kimliği (`ble_companies`), `0x004C` Apple Continuity (AirPods/Beats modelleri, AirDrop, FindMy, iBeacon), `0x0075` Samsung (SmartTag/Galaxy), `0x0006` Microsoft Swift Pair / Windows ve Service Data UUID (`0xFE95` MiBeacon, `0xFEED` Tile, `0xFD6F`, `0xFCF1/0xFE9F` Google) etiketlerini çözer, Türkçe/UTF-8 noktalama işaretlerini korur ve çözülen GATT isimlerini oturum içi 32 girişlik LRU önbellekte saklar. GATT okumaları taramadan 120 ms sonra ve en güçlü RSSI (`> -92 dBm`) sırasıyla yapılır.
  - **BLE Scan menüsü de GATT çözer:** `SCANTIME` 8 saniyeye yükseltildi, `setMaxResults(0xFF)` eklendi; reklamda isim yayınlamayan cihazlar için Bağımsız `BLE Scan` menüsünde de RSSI öncelikli GATT okuması yapılır, isim yanında `RSSI` (`dBm`) ve son iki MAC okteti `[XX:YY]` gösterilir.
  - **BLE adres tipi koruması:** `DeviceInfo` → `SelectedDevice` → `NimBLEAddress` zinciri boyunca `addressType` taşınır; rastgele (resolvable) adresli cihazlara PUBLIC zorlanması kaldırıldı.
  - **Saat / UTC / NTP:** `updateClockTimezone()` ve `restorePersistedClock()` POSIX `TZ=UTC0` sabitlemesiyle WireGuard `configTime()` / Newlib `localtime()` çift ofset hatasını önler; `forceUpdate()` sonrası `pool.ntp.org` yanıt vermezse `time.cloudflare.com` ve `time.google.com` yedek sunucularını dener, yuvarlanmış float ofset (`lroundf`) kullanır ve anında NVS'e yazar. `setClock()` içinde `Esc` / `Main Menu` iptal kontrolü, `LITE_VERSION` için düzeltilmiş `-3.5` saat dilimi (hatalı `0.5` kaldırıldı), çevrimdışı DST anlık saat kaydırma, 24 saat seçimi için doğrudan `00–23` girişi ve anlık `timeStr` güncellemesi eklendi.
  - **WiFi / Ninebot canlı tarama sayacı:** `wifiConnectMenu()` ve `wifiConnecttoKnownNet()` artık `WiFi.scanNetworks(true)` tabanlı `wifiScanWithProgress()` ile geçen süreyi (`0.Xs`) ve noktalı ilerlemeyi canlı günceller (`Esc` iptal destekli); `ble_ninebot.cpp` da `Scanning Xs - N found` geri sayımı kullanır.
  - **nRF24 SPI / teşhis ve güç profili:** `BRUCE_EVOLUTION` profillerinde jumper/kondansatörsüz kararlılık için `-DRF24_SPI_SPEED=2000000` (2 MHz) uygulanır; `nrf_start()` kardeş SPI CS hatlarını (`SD=G7, CC1101=G2, PN532=G43, W5500, LoRa`) `HIGH`'a çeker, `!sdcardMounted` iken `sdcardSPI.end()+begin()` ile pin matrisini kesin sıfırlar ve 3 kez dener. `evo_nrf diag` seri komutu eklendi (`misoIn/misoPullup`, bit-bang SPI testi ve 2 MHz / 500 kHz ham register dökümü). Ayrıntı: [docs/NRF24-WIRING.md](docs/NRF24-WIRING.md).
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

### 3. Derleme Profilleri ve Yayın Dosyaları (`v0.4`)

| Ortam (`pio run -e ...`) | Yayın İkili Dosyası (sabit ad) | Sürüm | Özellik Kapsamı |
| :--- | :--- | :--- | :--- |
| `m5stack-sticks3` | — (yalnızca referans) | `dev` | Stok Bruce v1.17 referansı (dokunulmamış, dağıtılmaz) |
| `m5stack-sticks3-evolution` | `BruceEvolution-m5stack-sticks3.bin` (`Bruce-m5stack-sticks3-evolution.bin`) | `0.4` | **Tam özellikli** (WiFi, NimBLE, CC1101, nRF24, IR, Spectrum, WebUI, BadUSB, ESP-NOW, GPS, `ESP32-PsRamFS`, `mquickjs`, ES8311 Hoparlör+Mikrofon, NFC/RFID, WireGuard, LibSSH) + tüm Evolution yamaları + BLE Death Attack |
| `m5stack-sticks3-evolution-lite` | `BruceEvolution-m5stack-sticks3-lite.bin` (`Bruce-m5stack-sticks3-evolution-lite.bin`) | `0.4` | **Hafif (`LITE_VERSION=1`)**: `[env_light]` kütüphane seti + `M5Unified` + mikrofon/FFT + CC1101 + nRF24 + BLE + WiFi + WebUI (M5Launcher `bruce1` yuvasına uyumlu) |

> **Sabit asset adları:** Release dosyaları `BruceEvolution-m5stack-sticks3.bin` ve `BruceEvolution-m5stack-sticks3-lite.bin` adlarıyla yayınlanır. Bu sayede `releases/latest/download/<ad>` bağlantısı **her zaman en son sürümü** verir; web flasher, M5Launcher kataloğu ve dokümanlar sürüm numarası güncellemesi gerektirmez.

### 4. Doğrulanmış `v0.4` Derleme Ölçümleri

PlatformIO `espressif32@55.3.39` (ESP-IDF `v5.5.4-dirty`) ile doğrulanmış final `v0.4` değerleri:

| Metrik | `m5stack-sticks3-evolution` (`0.4`) | `m5stack-sticks3-evolution-lite` (`0.4`) | Stok `m5stack-sticks3` (referans) |
| :--- | ---: | ---: | ---: |
| **PIO RAM (`.data + .bss`)** | `133,156 B` (`%40.6`) | `117,076 B` (`%35.7`) | `133,652 B` (`%40.8`) |
| **PIO Flash (8 MB)** | `4,708,483 B` (`%56.1`) | `2,807,391 B` (`%33.5`) | `4,772,303 B` (`%56.9`) |
| **Birleşik `.bin` (`0x0`)** | `4,774,560 B` | `2,873,440 B` | `4,838,384 B` |

| Yayın Dosyası | SHA-256 |
| :--- | :--- |
| `BruceEvolution-m5stack-sticks3.bin` | `D1A8936038CC149FC290B9FE1B2111F544AF4CA927E81A601EC797F76B32F24F` |
| `BruceEvolution-m5stack-sticks3-lite.bin` | `32F19AA17F63DF6CDAC78D64FBA16A8238A63C991AD54E28E78C330A5B00C37C` |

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

### 2. BruceEvolution v0.4 Features and Fixes

The stock `[env:m5stack-sticks3]` target stays untouched as a fallback baseline. See [docs/BUGS-AND-OPTIMIZATIONS.md](docs/BUGS-AND-OPTIMIZATIONS.md) for the full technical changelog:

- **v0.4 — BLE Spam really transmits, nRF24 diagnostics are honest:**
  - **The actual "BLE Spam does nothing" root cause:** the advertising interval (`setMinInterval`) was set equal to the dwell (40 ms interval for a 40 ms dwell). The host was stopped before a single advertising event completed, while the UI counted every loop tick as a "sent" packet. The interval is now pinned to the BLE floor (`0x20` = 20 ms) and the dwell decides how many events go out.
  - **The first packet always left on the chip's real public MAC:** init only called `esp_iface_mac_addr_set()`; NimBLE's own random address and `own-addr-type` were never set. Every address change now goes through one helper (`bleSpamSetMac`).
  - **Invalid random address:** the random-static bits were written to the wrong end of the little-endian address (`addr_le[0]` instead of `[5]`), and `generateRandomMac()` set the irrelevant IEEE U/L bit. Both produced addresses `ble_hs_id_set_rnd()` rejects as non-static.
  - **iBeacon poisoned the chip MAC table:** `esp_iface_mac_addr_set()` writes the in-RAM MAC table that the controller latches at init, so after iBeacon **every** later BLE session (BLE Send, scan) came up on a random MAC. iBeacon now uses the same scoped helper and reports a refused `start()` instead of pretending to beacon.
  - **Verified on device:** 8 spam types × 50 packets, **0 refused starts**, a different valid static-random MAC per packet (`F5`, `D4`, `D2`, `D8`, `F9`, `C9`, `CA`, `C8` — all with the top two bits `11`), and BLE scan plus GATT naming still work afterwards.
  - **Crash fixes (from audit):** `executeRapidConnection()` deinit'ed the stack 20 times while holding a characteristic pointer from the caller's freed client (use-after-free); `jamAndConnect()` had the same pattern. `cleanupAllClients()` no longer touches entries after the host is gone; `stopBLEStack()` no longer leaves the global `pBLEScan` dangling; the "… and more devices" row had an empty `std::function` and aborted the device when selected.
  - **nRF24 — the root cause is hardware:** `evo_nrf diag` now actually measures the MISO idle level (the old read happened before any `pinMode`, so it always returned 0). Measured: `1` with pull-up, every register `0xFF` → the module does not answer SPI. The real software defects around it are fixed: sibling-CS parking drove PN532 CS (`G43`) as an output and permanently detached UART TX; MouseJack/JS forced `PA_MAX` and bypassed the no-capacitor profile; the spectrum sweep left CE HIGH between sweeps; `validateSpiPins()` took its argument by value so it never sanitised anything.
  - **v0.4 (fix batch 3) — the payload was on air, but receivers dropped it:**
    - **The real root cause — wrong PDU type.** With the peripheral role compiled in, NimBLE advertises **ADV_IND (connectable)** by default. In ADV_IND the Bluetooth spec makes the **Flags AD** element mandatory; the Apple/Android payloads fill all 31 bytes, so there is no room for Flags and scanners **discard the packet as malformed**. Worse, one willing phone connecting stops advertising entirely. `setConnectableMode(NON)` alone is not enough either: NimBLE maps `(conn=NON, disc=GEN)` to **ADV_SCAN_IND**, which is still scannable and still wants Flags. Both must be NON to get a real `ADV_NONCONN_IND`.
    - **TX power never reached the PHY.** `esp_ble_tx_power_set(ADV)` returns `0xFF` on ESP32-S3 (the enhanced-tx-power rework broke the setter on this target too). Measured: `tx_level=-1` and **-63 dBm** over the air. Switched to `esp_ble_tx_power_set_enhanced()`; the readback is now `11` = P9 (+9 dBm, the S3's hardware maximum).
    - **Dwell measured over the air:** Apple advertisements in 5 s — `adv_ms=5` → **153**, `12` → 18, `20` → 21, `40` → 1. The controller emits the first event immediately, so a dwell below one advertising interval wins; 12 ms and up just re-send the same address.
    - **Proof:** a connect attempt to the spammer is rejected → the PDU really is non-connectable. 153 advertisements in 5 s, 173/176 valid static-random MACs.
    - **Death Attack no longer lies:** the nRF24 channel table was `{37,38,39}` — but RF24 channel *n* is 2400+*n* MHz, so the carrier sat on **2437-2439 MHz** and never touched a BLE advertising channel (2402/2426/2480). Corrected to `{2, 26, 80}`. `sweepBursts` counted wall clock and went green with no module; it now requires a verifiably active carrier. BLOCK passed `holdMs=0` yet printed "Held the link for Ns"; FLOOD claimed to hold a link it never held.
    - **The structural truth is now stated:** standard BLE cannot tear down a connection owned by a third device — only jamming (nRF24) can. LINK_DROP/BLOCK therefore do connection hogging and the screen says **"Own links only, not other devices'"**.
    - **Same sweep:** FastPair popup double-wrapping (Android's Fast Pair parser never saw it), `generateRandomMac()` wrong bit pattern, `stopBLEStack()` use-after-free, `disPlayBLESend()` fake connect, BLE Suite 31-byte overflow, `advertisingSpam` counter, iBeacon MAC poisoning.
  - **v0.4 (fix batch 2) — Spam is genuinely 4x faster and the clock works from the first frame:**
    - **Two config bugs that cancelled the speed fix:** `bleSpamSaveConfig()` wrote `tx_init = 1` while `bleSpamLoadConfig()` compared against `>= 2`, so every save looked like a first boot and the next load discarded the user's `adv_ms`. Separately, `gap_ms` legitimately allows 0 but the loader clamped it to a minimum of 1, so every saved run silently gained 1 ms per packet (200 -> 167 pkt/s). Both are fixed and the schema version is now 3, which re-seeds devices still holding the old 40 ms dwell in NVS.
    - **Dwell is now the real knob (measured on device):** `adv_ms` 2 -> 334 pkt/s, 5 (default) -> **200 pkt/s**, 10 -> 100, 20 -> 50. The advertising interval stays pinned at the 20 ms BLE floor because the controller emits the first event as soon as `adv_start()` returns.
    - **Over-the-air verification, measured for the first time:** a rising counter does not prove packets left the antenna. Measured from a second radio (`tools/ota_spam_check.py`): baseline **12** -> spam **587** packets (**48.9x**), 193 distinct addresses. The captured payload is `4C 00 07 19 07 0E 20` (`07` = new device, `0E20` = AirPods Pro).
    - **The clock was stuck at `--:--`:** `init_clock()` left `clock_set = false` on a board without an RTC and only `restorePersistedClock()` could flip it; a device that had never synced had nothing in NVS, so the field stayed blank forever. It is now seeded from the build timestamp, any newer stored epoch still wins, and NTP/GPS overwrite it later.
    - **nRF24 diagnosis was misleading:** the old probe called `digitalRead()` before any `pinMode` (always 0), and a pull-up alone cannot tell a missing module from a healthy idle bus. A pull-down read plus the CS/CE levels were added. Actual result: `misoPullup=1 misoPulldn=0 ST=0x00 CS=1 CE=0` -> MISO is not driven **and** the module is unpowered (GND present, 3V3 absent). Firmware is not the cause.
  - **nRF24 safety note:** never wire `EXT_5V` (HAT2 pin 3) to the module — an nRF24 is 3.3 V only and burns on 5 V. The diagnostic reports that rail's state but never switches it; power comes from `3V3` (pin 13).
- **v0.3 — Name resolution, honest results, and the clock:**
  - **Unnamed-MAC root cause:** `bleScanDevices()` stored `name = MAC` for nameless devices, so the GATT pass treated them as *already resolved* and skipped them. That is why the same device showed a name on one scan and a bare MAC on the next. An empty string now means "no identity yet", making the device a GATT candidate.
  - **Class label ≠ product name:** `bleAdvertisementLabel(dev, false)` no longer returns `Windows Device`, `Apple Device`, `Audio`, `Headset`, etc.; those were cached as if they were real names and blocked GATT. New `bleLabelIsGeneric()` tells them apart; the list shows them with a `[last-two-MAC]` suffix.
  - **Scan coverage and speed:** GATT candidate budget 8 → 16; devices that refuse a connect or expose no identity are negatively cached for 120 s. **Measured: an 8 s scan went from 28 s to 10 s, and 4–5 devices became 7.**
  - **Live counter:** the per-second countdown looked frozen; it now repaints every 100 ms as `Scanning 7.3s left — N found`.
  - **False successes removed:** a comment/DELAY-only DuckyScript reports `No key commands in script` instead of "executed"; DoS connection flood no longer counts a peer merely accepting a link as success (it reports accepted/refused); advertising spam counts ad cycles, not a fabricated packet count.
  - **Clock honesty:** a board without an RTC seeded a fixed date and set `clock_set = true`, so the status bar and CLI showed a confident, wrong clock. It now stays unset until NVS/NTP provides a real time (`clock`/`date` → `Clock not set`). "Set Time Manually" hardcoded 20 June; it keeps today's date. The DST toggle is deterministic first (±3600 s) and NTP then writes the absolute time, so the flag and the clock can never disagree or double-shift. The first sync persists to NVS immediately.
  - **BLE Death `BLOCK` mode (new):** keeps taking the target's link away for the whole run (carrier-assisted when an nRF24 is present) and reports "Kept the link down for Ns" plus **"Stops the moment you let go"**. Still a top-level `Bluetooth > BLE Death Attack` entry.
  - **Top-left corner is the clock again:** with no time source the status bar printed `BRUCE 0.3` in the clock slot. That slot is the clock: it now shows `--:--` until a time is known (version lives in Config/About), and when automatic NTP is on plus a saved WiFi network exists it connects once at boot to fill the clock. No saved network, no attempt.
  - **BLE Spam actually on air:** per-packet MAC rotation is back (Flipper model: stop → change address → start). The previous "one address, continuous" change made iOS/Android ignore the stream after ~1 s, which is why no popup appeared. `adv_ms` default went 5 ms → 40 ms (below the 20 ms BLE floor nothing was transmitted) and the stored NVS value is reseeded once. Measured: 84 packets in 5 s, a different MAC for each.
  - **`display dump` panic:** an 8 KiB buffer lived on the `serialcmds` task stack, so the command died with `Guru Meditation Error: Cache error`. Moved to the heap and bounded.
  - **Honest nRF24 state:** `isNRF24Available()` re-checks `isChipConnected()` on every call (a module lost mid-session no longer reads ACTIVE) and honours the configured power profile. `isPVariant()` is reported only when the chip actually answers (on a dead MISO bus two `0x00` FEATURE reads compared equal and printed a false `yes`). The MISO pull-up probe settle went from 20 µs to 3 ms.
  - **Measured nRF24 status (COM10):** `misoIn=0 misoPullup=0` even with a 3 ms pull-up, every register `0x00`, `nrf_start=FAIL isChipConnected=no isPVariant=n/a`. The module is **genuinely not detected**; that is a wiring/power fault, not firmware (check 3V3, GND, 2×4 pin order).
- **v0.2 — BLE correctness and a new attack module:**
  - **BLE Death Attack (new):** Standalone entry in the Bluetooth menu. `Sweep` (nRF24 hopping carrier on advertising channels 37/38/39), `Link Drop` (connect → hold 120 ms → terminate), `Flood` (repeated connect attempts) and `Mass` (drop + flood against every scanned device). Duration selectable at 10/20/30/60 s. Reports only what the radio actually did. Serial CLI: `evo_ble_death sweep|drop|flood|mass [seconds]`.
  - **Scan coverage (root cause):** The old code ran an active *and* a passive `getResults(duration, false)` call; in NimBLE 2.5.1 that call clears the result vector every time, so the second scan discarded everything the first one found. Replaced with one continuous active scan, `setMaxResults(0xFF)` and a `SCAN_INT=100` / `SCAN_WINDOW=99` duty cycle. Measured: 2–3 devices → **5–6 devices** in the same room.
  - **Live scan counter:** `Scanning 4s left — 7 found`, repainted every 200 ms, so the device count visibly climbs while the window counts down.
  - **Name / MAC consistency & session cache:** `ScannerData`'s snapshot cache validates against `dataVersion`; `ble_names.cpp` decodes extended Company IDs (`ble_companies`), Apple Continuity `0x004C` subtypes/AirPods/Beats models (`FindMy`, `iBeacon`, `AirDrop`, `AirPlay`), Samsung `0x0075`, Microsoft `0x0006` Swift Pair, and Service Data UUIDs (`0xFE95` MiBeacon, `0xFEED` Tile, `0xFD6F`, `0xFCF1/0xFE9F` Google), transliterates UTF-8 Turkish/smart-quote characters, and stores resolved identities in a 32-entry session LRU cache. GATT lookups run after a 120 ms controller settle, prioritized by strongest RSSI (`> -92 dBm`).
  - **BLE Scan menu resolves GATT & sorts by RSSI:** `SCANTIME` raised to `8 s`, `setMaxResults(0xFF)` enabled, menu sorts strongest signal first with `(dBm)` and `[XX:YY]` short MAC hints.
  - **BLE address-type preservation:** `addressType` is carried through `DeviceInfo` → `SelectedDevice` → `NimBLEAddress`; forcing PUBLIC on resolvable-random devices is gone.
  - **Clock / UTC / NTP:** `updateClockTimezone()` and `restorePersistedClock()` lock POSIX `TZ=UTC0` so `wg.cpp` / Newlib `localtime()` never double-shifts `rtc`; `forceUpdate()` falls back from `pool.ntp.org` to `time.cloudflare.com` and `time.google.com`, rounds fractional offsets (`lroundf`), and persists to NVS immediately. `setClock()` now honors `Esc`/`Main Menu` cancel, replaces invalid `0.5` with `-3.5` in `LITE_VERSION`, shifts DST offline (`±3600 s`), enters 24-hour hours directly (`00–23`), and updates `timeStr` on 24h toggle.
  - **Live scan progress on WiFi / Ninebot:** `wifiConnectMenu()` and `wifiConnecttoKnownNet()` use non-blocking `wifiScanWithProgress()` with elapsed seconds (`Esc` abort); `ble_ninebot.cpp` displays a live `Scanning Xs - N found` countdown.
  - **nRF24 SPI / diagnostics & power profile:** `BRUCE_EVOLUTION` targets use `-DRF24_SPI_SPEED=2000000` (2 MHz) for jumper-wire reliability; `nrf_start()` pulls sibling CS pins (`SD=G7, CC1101=G2, PN532=G43, W5500, LoRa`) HIGH, resets `sdcardSPI.end()+begin()` when `!sdcardMounted`, retries 3×, and applies `PA_LOW` immediately in no-capacitor mode. Added `evo_nrf diag` CLI command (`misoIn/misoPullup`, bit-bang SPI register probe, 2 MHz / 500 kHz raw reads). Details: [docs/NRF24-WIRING.md](docs/NRF24-WIRING.md).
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

### 3. Build Profiles and Release Binaries (`v0.4`)

| Environment (`pio run -e ...`) | Release Binary (stable name) | Version | Scope |
| :--- | :--- | :--- | :--- |
| `m5stack-sticks3` | — (reference only) | `dev` | Reference stock Bruce v1.17 profile (not released) |
| `m5stack-sticks3-evolution` | `BruceEvolution-m5stack-sticks3.bin` (`Bruce-m5stack-sticks3-evolution.bin`) | `0.2` | **Full-featured** (WiFi, NimBLE, CC1101, nRF24, IR, Spectrum, WebUI, BadUSB, ESP-NOW, GPS, `ESP32-PsRamFS`, `mquickjs`, ES8311 Speaker+Mic, NFC/RFID, WireGuard, LibSSH) + all Evolution patches + BLE Death Attack |
| `m5stack-sticks3-evolution-lite` | `BruceEvolution-m5stack-sticks3-lite.bin` (`Bruce-m5stack-sticks3-evolution-lite.bin`) | `0.2` | **Ultra-lean (`LITE_VERSION=1`)**: `[env_light]` deps + `M5Unified` + Mic/FFT + CC1101 + nRF24 + BLE + WiFi + WebUI (fits M5Launcher `bruce1` slot) |

> **Stable asset names:** releases ship `BruceEvolution-m5stack-sticks3.bin` and `BruceEvolution-m5stack-sticks3-lite.bin`, so `releases/latest/download/<name>` always resolves to the newest build. The web flasher, M5Launcher catalog and docs never need a version bump.

### 4. Verified `v0.4` Build Benchmarks

Measured with PlatformIO `espressif32@55.3.39` (ESP-IDF `v5.5.4-dirty`):

| Metric | `m5stack-sticks3-evolution` (`0.4`) | `m5stack-sticks3-evolution-lite` (`0.4`) | Stock `m5stack-sticks3` (reference) |
| :--- | ---: | ---: | ---: |
| **PIO RAM (`.data + .bss`)** | `133,156 B` (`40.6%`) | `117,076 B` (`35.7%`) | `133,652 B` (`40.8%`) |
| **PIO Flash (8 MB)** | `4,708,483 B` (`56.1%`) | `2,807,391 B` (`33.5%`) | `4,772,303 B` (`56.9%`) |
| **Merged `.bin` (`0x0`)** | `4,770,800 B` | `2,871,216 B` | `4,838,384 B` |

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
