# M5StickS3 Donanım Haritası ve Modül Bağlantı Rehberi

> **Rehberler:** [Donan?m](HARDWARE-AND-WIRING.md) ? [nRF24 ba?lant?s?](NRF24-WIRING.md) ? [Kontrol ve men?ler](CONTROLS-AND-MENUS.md) ? [Derleme/Flash/Kurtarma](BUILD-FLASH-RECOVERY.md) ? [Hata kayd?](BUGS-AND-OPTIMIZATIONS.md) ? [Kar??la?t?rma](COMPARISON.md) ? [Launcher katalo?u](LAUNCHER-CATALOG.md)


Bu rehber, **M5StickS3** (`ESP32-S3-PICO-1-N8R8`) kartı üzerinde **BruceEvolution** çalıştırırken bilmen gereken tüm pinleri, harici RF/NFC/GPS bağlantılarını ve kartı yakmamak için dikkat etmen gereken donanım sınırlarını özetler.

### English summary

- Shared SPI bus: `SCK=G5`, `MISO=G4`, `MOSI=G6`; CS pins: SD `G7`, CC1101 `G2`, nRF24 `G8` (`CE=G1`), PN532 `G43`.
- Grove I2C: `SDA=G9`, `SCL=G10`; internal `sys_i2c`: `SDA=G47`, `SCL=G48` (PMIC, ES8311, BMI270).
- IR: TX `G46`, RX `G42`. Buttons: `SEL=G11`, `DW=G12`. USB: `D-=G19`, `D+=G20`.
- Never drive `G26..G37` (flash/PSRAM) or the display/USB pins; power external modules from the correct rail and add a 10-47 µF capacitor across nRF24 VCC/GND.
- **nRF24L01+ wiring (Hat2 pin numbers):** `GND`→1, `VCC`(3V3)→13, `SCK`→2, `MISO`→4, `MOSI`→6, `CSN`(G8)→9, `CE`(G1)→7, `IRQ` left open. Solder the capacitor directly across the module's VCC/GND legs, keep every wire under 10 cm, and never power it from `EXT_5V`/`5V_IN` — the module is 3.3 V only and burns on 5 V.
- **nRF24 module header (physical, antenna up, pins toward you):** **2 rows × 4 columns.** Upper row (nearest the antenna), left to right: `1 GND | 2 VCC | 3 CE | 4 CSN`. Lower row: `5 SCK | 6 MOSI | 7 MISO | 8 IRQ`. Top-left is pin 1, bottom-right is pin 8 — the Nordic reference-module `J1` order. Pin 1 is the square pad and also the only pin with continuity to the metal shield. Read as four rows of two instead, you wire VCC to CE and the module never answers SPI.
- **CC1101 has two physical variants:** a single-row 8-pin DIP (`GND, VCC, GDO0, CSN, SCK, MOSI, MISO, GDO2`) and a 2×4 (`VCC/GND, MOSI/CLK, MISO/GDO2, GDO0/CSN` in columns). The 2×4 order differs between vendors and some clones mirror the two columns, so always follow the silk-screen labels, never the position — identify `GND` by continuity to the shield, then `VCC` by its 0.4-0.7 V diode drop.
- **v0.2 power profile:** `NRF24 > Power: Capacitor ok | No capacitor`. With no capacitor the firmware drops to `RF24_PA_LOW`, widens the hop spacing and re-inits the radio automatically if it drops off the SPI bus mid-TX. Ask once on first menu entry and persists to `/bruce.conf`.
- **Verify pin 1 on every module** with the square solder pad, a continuity test to the metal shield (`GND`) or a diode test for `VCC` before applying power.
- Full pin tables, Hat2-Bus pinout and per-module wiring follow in Turkish.

---

## 1. M5StickS3 Donanım Özeti

| Bileşen | Teknik Özellik | Not / Adres |
| :--- | :--- | :--- |
| **SoC** | `ESP32-S3-PICO-1-N8R8` (Çift çekirdek Xtensa LX7, 240 MHz) | Wi-Fi 2.4 GHz + BLE 5.0 |
| **Flash / PSRAM** | 8 MB QIO Flash + 8 MB Octal PSRAM (OPI) | `G26..G37` Flash/PSRAM için rezerve |
| **Ekran** | 1.14" IPS `ST7789P3` (135×240 px) | `SPI3_HOST`: `SCLK=G40`, `MOSI=G39`, `CS=G41`, `DC=G45`, `RST=G21`, `BL=G38` |
| **Dahili I2C (`sys_i2c`)** | `SDA=G47`, `SCL=G48` | `M5PM1` (`0x6E`), `ES8311` (`0x18`), `BMI270` (`0x68`) |
| **Ses (Codec + Amp)** | `ES8311` 24-bit codec + MEMS mikrofon + `AW8737` 1W hoparlör | `BCLK=G17`, `WS=G15`, `DOUT=G14`, `DIN=G16`, `MCLK=G18` |
| **Kızılötesi (IR)** | Dahili IR Verici / Alıcı | `IR TX=G46`, `IR RX=G42` |
| **Fiziksel Tuşlar** | 2 kullanıcı tuşu (`ACTIVE_LOW`) | `SEL=G11` (ön yüz), `DW=G12` (yan yüz) |
| **Grove (Port.A)** | HY2.0-4P konnektör (`EXT_5V` destekli) | `SDA/TX=G9`, `SCL/RX=G10` |
| **Genişleme Portu** | Üst 16 pin `Hat2-Bus` (2.54 mm) | `G0..G8`, `G43`, `G44` + güç hatları |
| **Batarya & Güç** | 250 mAh LiPo + `M5PM1` PMIC | USB-C OTG (`GPIO19=D-`, `GPIO20=D+`) |

> **Önemli uyumluluk notu:** StickS3'teki `G0` (`Boot`) pini aynı zamanda dahili güç yöneticisine (`M5PM1`) bağlıdır ve SPI saat hattını (`SCK`) sürmeye uygun değildir. Bu yüzden eski M5StickCPlus (1.1 ve 2) için üretilmiş **Hat Mini JoyC (U156)**, **Hat Mini EncoderC (U157)** ve **Hat 18650C (U080)** gibi aksesuarlar StickS3 ile çalışmaz.

---

## 2. Hat2-Bus (16-Pin) ve Grove Pin Haritası

Cihaza önden (ekrandan) bakarken üstteki 2×8 pinlik **Hat2-Bus** soketinin sol sütunu tek numaralı, sağ sütunu çift numaralı pinlerden oluşur:

| Sol Pin (Tek) | Sinyal | Sağ Pin (Çift) | Sinyal / Bruce Görevi |
| :---: | :--- | :---: | :--- |
| **1** | `GND` | **2** | `G5` (`SPI SCK`: SD / CC1101 / nRF24 / PN532) |
| **3** | `EXT_5V` (5V çıkış/giriş) | **4** | `G4` (`SPI MISO`: ortak veri dönüşü) |
| **5** | `G0` (`Boot` / Strapping) | **6** | `G6` (`SPI MOSI`: ortak veri çıkışı) |
| **7** | `G1` (`nRF24 CE`) | **8** | `G7` (`SD Card CS`) |
| **9** | `G8` (`nRF24 CSN`) | **10** | `G43` (`PN532 SPI CS` veya `UART TX`) |
| **11** | `BAT` (Doğrudan pil) | **12** | `G44` (`UART RX`) |
| **13** | `3V3` (`3V3_L2` regüle) | **14** | `G2` (`CC1101 CSN`) |
| **15** | `5V_IN` (5V giriş) | **16** | `G3` (`CC1101 GDO0`) |

**Grove HY2.0-4P Portu:**
- Pin 1 (Siyah): `GND`
- Pin 2 (Kırmızı): `EXT_5V` (5V)
- Pin 3 (Beyaz): `G9` (`I2C SDA` / `GPS TX` / `M5 RF433T`)
- Pin 4 (Sarı): `G10` (`I2C SCL` / `GPS RX` / `M5 RF433R`)

---

## 3. Harici Modül Bağlantı Tabloları

StickS3 üzerinde **SD Kart, CC1101, nRF24L01 ve PN532 (SPI)** aynı ana SPI hattını (`SCK=G5`, `MISO=G4`, `MOSI=G6`) paylaşır. Her modülün `CS` (Chip Select) ve kontrol (`CE`/`GDO0`) pini ayrıdır. İlk denemede modülleri tek tek bağlayıp doğrulamak hata ayıklamayı çok kolaylaştırır.

### A. CC1101 (Sub-GHz 300–928 MHz)

| CC1101 Pini | StickS3 Pini | Hat2 Pin No | Not |
| :--- | :--- | :---: | :--- |
| `VCC` | `3V3` | 13 | Kesinlikle 3.3V ver (5V yakar) |
| `GND` | `GND` | 1 | Kısa ve sağlam şase |
| `SCK` | `G5` | 2 | Ortak SPI Clock |
| `MISO` | `G4` | 4 | Ortak SPI MISO |
| `MOSI` | `G6` | 6 | Ortak SPI MOSI |
| `CSN` | `G2` | 14 | CC1101 Chip Select |
| `GDO0` | `G3` | 16 | RX/TX veri ve kesme pini |
| `GDO2` | Boş | - | Bruce varsayılanında kullanılmaz |

#### Modülün kendi üzerindeki fiziksel pin dizilimi

CC1101 modülleri **tek tip değildir**; piyasada iki farklı fiziksel dizilim var ve ikisi de aynı elektriksel bağlantıyı kullanır. Elindeki kartın hangisi olduğunu **pin sayısından** anlarsın.

**Varyant 1 — 8 pin tek sıra (DIP), en yaygın.** Ebyte `E07-M1101D` ve çoğu SMA konnektörlü kart bu dizilimi kullanır. Anten konnektörü üstte, pinler altta tek sıra:

| Pin No | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| Sinyal | `GND` | `VCC` | `GDO0` | `CSN` | `SCK` | `MOSI` | `MISO` | `GDO2` |

**Varyant 2 — 2×4 çift sıra (küçük mavi kart).** Pinler kartın alt kenarında 4+4 dizilir. Bu dizilim **karttan karta değişir ve bazı klonlarda sol/sağ sütun aynalanmıştır**; aşağıdaki tablo yalnızca ipek baskı birebir eşleşiyorsa geçerlidir:

| Konum | Sol sütun | Sağ sütun |
| :--- | :--- | :--- |
| **1. sıra** | `VCC` | `GND` |
| **2. sıra** | `MOSI` | `CLK` (`SCK`) |
| **3. sıra** | `MISO` | `GDO2` |
| **4. sıra** | `GDO0` | `CSN` |

> **Kural:** İki varyantın pin numaraları farklıdır. **Körlemesine pozisyona göre bağlama** — kartın üzerindeki ipek baskı etiketleri (`VCC`, `GND`, `CSN`, `GDO0` …) oku ve ona göre bağla. Etiket okunmuyorsa aşağıdaki multimetre testiyle `GND` ve `VCC`'yi kesinleştir.

**Pin 1'i kesin olarak bulma (her iki varyant):**

1. **Kare lehim pedi:** Pin 1'in pedi kare, diğerleri yuvarlak/dikdörtgendir.
2. **Multimetre süreklilik testi:** Kart kapalıyken modülün metal ekranına bir prob, pinlere diğer probu değdir. Süreklilik veren pin `GND`'dir.
3. **Diyot testi (`VCC` doğrulama):** `GND`'yi bulduktan sonra kırmızı probu `GND`'ye, siyah probu aday pinlere değdir. `VCC` pini tipik olarak ~0.4–0.7 V diyot düşümü gösterir (ESD diyotu üzerinden). Bu test yanlış `VCC` bağlamayı eler.

Menü doğrulama: `RF > Config > RF Module > CC1101` seçili olmalıdır.

### B. nRF24L01+PA+LNA (2.4 GHz Spectrum / MouseJack / Jammer)

Harici antenli **`nRF24L01+PA+LNA`** modelini kullan; anteni olmayan çıplak PCB'li modül çalışır ama menzili ~10 m'de kalır. Modül **3.3 V** ile çalışır, **5 V verilirse yanar**.

> Adım adım fotoğraf tarifi, kapasitör lehimleme ve doğrulama için ayrı rehber: **[NRF24-WIRING.md](NRF24-WIRING.md)**.

#### Pin tablosu (tek doğru kaynak)

| nRF24 Pini | StickS3 GPIO | Hat2 Pin No | Not |
| :--- | :--- | :---: | :--- |
| `GND` | `GND` | **1** | Kapasitörün eksi bacağı doğrudan buraya |
| `VCC` | `3V3` | **13** | **VCC–GND arasına 10–47 µF kapasitör şart** |
| `SCK` | `G5` | **2** | Ortak SPI Clock |
| `MISO` | `G4` | **4** | Ortak SPI MISO |
| `MOSI` | `G6` | **6** | Ortak SPI MOSI |
| `CSN` | `G8` | **9** | nRF24 Chip Select |
| `CE` | `G1` | **7** | Chip Enable |
| `IRQ` | Boş | — | Bağlanmaz (Bruce kullanmaz) |

#### Modülün kendi üzerindeki fiziksel pin dizilimi

Bu tablo, modülü ** anten yukarıda, pinler sana dönük** şekilde tutarken geçerlidir. Pin numaralandırması Nordic'in resmî `nRF24L01+ Reference Module` dokümanındaki `J1` konnektör tablosuyla birebir aynıdır:

| Sıra | 1. pin (en sol) | 2. pin | 3. pin | 4. pin (en sağ) |
| :--- | :--- | :--- | :--- | :--- |
| **Üst sıra** (antene en yakın) | **1** `GND` | **2** `VCC` | **3** `CE` | **4** `CSN` |
| **Alt sıra** (antenden uzak) | **5** `SCK` | **6** `MOSI` | **7** `MISO` | **8** `IRQ` |

```
        ┌──────────── anten ────────────┐
   1 GND   2 VCC   3 CE    4 CSN     ← üst sıra
   5 SCK   6 MOSI  7 MISO  8 IRQ     ← alt sıra
        └────────── alt kenar ─────────┘
```

Yani **en sol üst = 1 (GND)**, **en sağ alt = 8 (IRQ)**. Üst sıra 1-2-3-4, alt sıra 5-6-7-8.

**Pin 1'i kesin olarak bulmanın iki yolu:**

1. **Kare lehim pedi:** Pin 1'in (`GND`) lehim pedi dikdörtgen değil **kare**dir. Diğer 7 ped yuvarlak/dikdörtgendir. Antene en yakın sıradaki *sol* pindir.
2. **Multimetre süreklilik testi:** Cihaz kapalıyken modülün metal ekranına (veya antenin dış metaline) bir prob, pinlere diğer probu değdir. Süreklilik veren pin **`GND`** = pin 1'dir. Bu test yanlış bağlantıyı kesin olarak eler.

> **Yaygın yanlış:** Bazı topluluk görselleri pinleri `GND, VCC, SCK, MISO, MOSI, CSN, CE, IRQ` gibi işlev sırasına göre dizer. Bu **fiziksel dizilim değildir** ve `VCC` ile `GND`'yi ters bağlamana yol açar. Fiziksel sıra yukarıdaki tablodur.

#### Bağlantı şeması

```
      nRF24L01+PA+LNA                    Hat2-Bus soket (ekrandan bak)
    ┌──────────────────┐                     1   2
    │  GND ────────────┼────────────────────  1  (GND)
    │  VCC ────────────┼──────────────────── 13  (3V3)   ▲
    │                  │                    │            │ 10-47 µF
    │  SCK ────────────┼────────────────────  2  (G5)     │ VCC-GND
    │  MISO ───────────┼────────────────────  4  (G4)     │ arasına
    │  MOSI ───────────┼────────────────────  6  (G6)     │ en yakın
    │  CSN ────────────┼────────────────────  9  (G8)     │
    │  CE ─────────────┼────────────────────  7  (G1)     │
    │  IRQ    (boş)    │                    │            │
    └──────────────────┘                    1   2 ────────┘
```

#### Adım adım takma sırası

1. Cihazı kapat (USB'yi çıkar, batarya düğmesiyle kapat).
2. Hat2-Bus pin numaralarını bul: cihaza **ekrandan** bakarken üstteki 2×8 soketin **sol sütunu tek** (1, 3, 5, 7, 9, 11, 13, 15), **sağ sütunu çift** (2, 4, 6, 8, 10, 12, 14, 16) numaralıdır. **Pin 1** sol üst köşedir.
3. Önce **GND (pin 1)** bağla.
4. **VCC (pin 13)** bağla. Kapasitörün eksi bacağını GND'ye, artı bacağını modülün VCC bacağına **en yakın noktada** lehimle.
5. SPI hatları: **SCK → pin 2**, **MISO → pin 4**, **MOSI → pin 6**.
6. Kontrol pinleri: **CSN → pin 9**, **CE → pin 7**.
7. `IRQ` boşta kalır.
8. Multimetre ile **3V3–GND arasını kısa devreye karşı** ölç.
9. Cihazı aç.

#### Kapasitör kuralı (en sık arıza nedeni)

Harici antenli `PA+LNA` modüller TX anında ani akım çeker. Besleme pinlerine en yakın noktaya **10–47 µF** (elektrolitik veya seramik) kondansatör lehimlenmezse iki hatadan biri olur:

- `NRF24 not found` veya `NRF24 module not detected`
- TX sırasında brownout reset (cihaz kendini yeniden başlatır)

Elektrolitik kullanıyorsan **kısa bacak (−) → GND, uzun bacak (+) → VCC**. Seramik kondansatörde polarite yoktur ve tepki hızı daha iyidir; **10 µF seramik** en pratik çözümdür.

#### Kapasitörsüz kullanım: `Power profile` (v0.2)

**Kapasitörün yoksa modülü yine de çalıştırabilirsin.** BruceEvolution v0.2, nRF24 menüsüne bir **güç profili** ekler:

```
NRF24 > Power: Capacitor ok      ← varsayılan, tam güç
NRF24 > Power: No capacitor      ← kapasitörsüz mod
```

Modül menüsünü **ilk kez** açtığında cihaz sana tek seferlik bir soru sorar ve cevabı `/bruce.conf` içine kaydeder; bir daha sormaz.

| | `Capacitor ok` | `No capacitor` |
| :--- | :--- | :--- |
| TX gücü | `RF24_PA_MAX` (~+20 dBm PA+LNA ile) | `RF24_PA_LOW` (~+5 dBm) |
| Kanal bekleme (jammer) | 1 ms (tam hız) | 6 ms (rail toparlanması) |
| BLE hop aralığı | 100 ms | 180 ms |
| Taşıyıcı açılışında settle | yok | 8 ms |
| Menzil | ~100 m+ | ~5–15 m |
| Brownout riski | kapasitör varsa yok | minimuma indirilir |

**Nasıl çalışır (teknik):** PA+LNA yükselteci TX anında tepe akım çeker. Kapasitör bu darbeyi emer; yoksa 3V3 rayı çöker ve ESP32 brownout reset atar. `No capacitor` profili darbe genliğini düşürür (PA_LOW), darbeler arasını açar (dwell/hop gecikmesi) ve ilk taşıyıcıyı yavaş başlatır. Ayrıca **otomatik kurtarma** devrede: modül TX sırasında SPI hattından düşerse jammer döngüsü 2 saniyede bir `isChipConnected()` kontrolü yapar ve `nrf24RecoverAfterBrownout()` ile radyoyu yeniden başlatır — senin müdahalen gerekmez.

Doğrulama: `NRF24 > NRF Jammer` ekranında `POWER: Low (no cap)` satırı görünür.

> **Not:** Bu profil bir *geçici çözümdür*, kalıcı çözüm değil. Kararlı tam güç için 10 µF seramik kondansatör hâlâ önerilir. Profil, kapasitörünü henüz edinmemiş veya lehimleyemeyen kullanıcıların cihazı hiç kullanamaması yerine düşük güçle çalıştırmasını sağlar.

#### Kablo ve parazit kuralları

Cihazın kendi `nrf_info()` uyarısı: *"This device is VERY sensible to noise, so long wires or passing near VCC line can make things go wrong."*

- Her kablo **en fazla 10 cm**, ideal **5 cm**.
- `SCK`, `MISO`, `MOSI` kablolarını **VCC kablosunun yanından geçirme**.
- Kabloları birbirine dolama; düz ve kısa tut.

> **Eski şema uyarısı:** Bazı topluluk şemalarında nRF24 `CSN` pini `G7` olarak yazılmıştır. StickS3 profilinde (`boards/m5stack-sticks3/interface.cpp`) **`G7` SD Kart `CS` pinidir**. nRF24 `CSN` için doğru pin **`G8`**, `CE` için **`G1`**'dir.

#### Doğrulama

| Yol | Komut / Menü | Beklenen |
| :--- | :--- | :--- |
| Menü | `NRF24 > Spectrum` | Grafik hareket eder (modül görüldü) |
| Menü | `NRF24 > Jammer` | Kanal numarası artar, `Any key stops` |
| Menü | `BLE > BLE Death Attack > Sweep` | `Carrier bursts` sayacı artar |
| Seri CLI | `evo_ble_death sweep 10` | `[DEATH] carrier bursts=N` |
| Seri CLI | `evo_ble_death sweep 10` (modül yok) | `[DEATH] SWEEP needs an NRF24 module (not detected)` |

#### Sık yapılan 3 hata

1. **CSN'yi G7'ye takmak.** G7 SD kartın CS pinidir; nRF24 orada cevap vermez. Doğrusu **G8**.
2. **G0'a bir şey takmak.** Hat2 pin 5'teki `G0` boot/strapping pinidir ve `M5PM1` güç yöneticisine bağlıdır; dokunma.
3. **5 V vermek.** `EXT_5V` (pin 3) ve `5V_IN` (pin 15) nRF24'ü yakar. Yalnızca pin 13 (3V3).

#### Diğer modüllerle birlikte kullanım

SD kart, CC1101, nRF24 ve PN532 **aynı SPI hattını** (`G5`/`G4`/`G6`) paylaşır; her birinin CS pini farklı olduğu için (SD=`G7`, CC1101=`G2`, nRF24=`G8`, PN532=`G43`) aynı anda takılabilirler. İlk kurulumda yine de **tek tek takıp doğrula** — bir arıza çıktığında hangi modülden geldiği anlaşılır.

### C. Paylaşımlı SPI + MicroSD Kart Okuyucu

| SD Modül Pini | StickS3 Pini | Hat2 Pin No | Not |
| :--- | :--- | :---: | :--- |
| `VCC` | `3V3` | 13 | 3.3V lojik uyumlu okuyucu kullan |
| `GND` | `GND` | 1 | Ortak şase |
| `SCK` | `G5` | 2 | Ortak SPI |
| `MISO` | `G4` | 4 | Ortak SPI |
| `MOSI` | `G6` | 6 | Ortak SPI |
| `CS` | `G7` | 8 | SD Card Chip Select |

Aynı SPI hattında birden fazla modül varken uzun veya gevşek jumper kablolar MISO hattında parazit yaratır. Kabloları 10 cm altında tut.

#### SD kart modülünün fiziksel pin dizilimi

SD kart okuyucuların çoğu **6 pin tek sıra** kullanır. İki yaygın sıra vardır ve **ikisi de aynı sinyalleri taşır**, sadece dizilim farklıdır:

| Varyant | Pin sırası (1 → 6) |
| :--- | :--- |
| **Yaygın (Catalex/LC Studio)** | `GND`, `VCC` (`3V3`), `MOSI`, `MISO`, `SCK`, `CS` |
| **Bazı klonlar** | `CS`, `SCK`, `MOSI`, `MISO`, `GND`, `VCC` |

> **Kural:** SD okuyucularda da etiketi oku. Etiket yoksa `VCC`–`GND` arasını multimetre ile bul, sonra kalan 4 pini etikete göre bağla. **`VCC`/`GND` ters bağlarsan kart ve SD okuyucu yanar.**

**3.3V zorunlu:** SD kartlar 3.3V ile çalışır. `EXT_5V` (Hat2 pin 3) veya `5V_IN` (pin 15) **kullanma**; seviye dönüştürücüsüz 5V, SD kartı kalıcı olarak bozar.

### D. PN532 NFC/RFID (I2C veya SPI)

PN532 kartının üzerindeki DIP switch konumuna göre iki bağlantı seçeneğin var:

**Seçenek 1: Grove I2C (Önerilen, sadece 4 kablo)**
- Switch: `SEL0=1, SEL1=0` (bazı kartlarda `Channel 1=ON, Channel 2=OFF`) — I2C modu.
- `VCC -> 3V3`, `GND -> GND`, `SDA -> G9`, `SCL -> G10`.
- Yalnızca seviye dönüştürücüsü olan kartlarda (Elechouse V3 gibi, manual'de `VCC: 3.3V~5V`) `EXT_5V` de kullanılabilir. Klon kartlarda 3V3'te kal — 5V karta kalıcı zarar verir.
- Menü: `RFID > Config > RFID Module > PN532-I2C`.

**Seçenek 2: Hat2-Bus SPI**
- Switch: `SEL0=0, SEL1=1` (SPI modu).
- `SCK=G5`, `MISO=G4`, `MOSI=G6`, `SS/CS=G43` (Hat2 Pin 10).
- Menü: `RFID > Config > RFID Module > PN532-SPI`.

> Not: `G43` aynı zamanda `UART TX` piniyle paylaşılır. PN532-SPI kullanırken harici UART modülü bağlama ve `Config > Dev Mode > Serial use UART` modunu açma.

#### PN532 kartının fiziksel pin dizilimi

PN532 **en çok karıştırılan modüldür** çünkü piyasada en az üç farklı başlık düzeni var ve hiçbiri diğerine benzemez. **Pozisyona göre değil, ipek baskı etiketine göre bağla.**

**Varyant 1 — Elechouse PN532 V3 (kırmızı kart, referans tasarım).** Üreticinin kendi V3 manual'ine göre kartın **iki tek sıra başlığı** vardır — 2×5 değil:

| Başlık | Pin sırası (1 → 8) |
| :--- | :--- |
| **8'li SPI / kontrol** | `SCK`, `MISO`, `MOSI`, `SS`, `VCC`, `GND`, `IRQ`, `RSTO` |
| **4'lü I2C** | `GND`, `VCC`, `SDA`, `SCL` |

I2C ve HSU **aynı pinleri paylaşır**: kartın ön yüzünde `SDA`/`SCL`, arka yüzünde `TXD`/`RXD` yazar. Mod anahtarı kartta `Channel 1 / Channel 2` (bazı klonlarda `SEL0 / SEL1`) olarak basılıdır:

| Çalışma modu | Channel 1 | Channel 2 |
| :--- | :---: | :---: |
| HSU (UART) | OFF | OFF |
| I2C | ON | OFF |
| SPI | OFF | ON |

**Varyant 2 — 2×5 çift sıra başlıklı klon.** Bazı ucuz klonlar 10 pini tek 2×5 başlıkta toplar. Bu dizilim **üreticiden üreticiye değişir ve doğrulanmış bir standart değildir**; aşağıdaki tablo yalnızca ipek baskın birebir eşleşiyorsa geçerlidir:

| Konum | Sol sütun | Sağ sütun |
| :--- | :--- | :--- |
| **1. sıra** | `SCK` | `MISO` |
| **2. sıra** | `MOSI` | `SS` |
| **3. sıra** | `VCC` | `GND` |
| **4. sıra** | `IRQ` | `RSTO` |
| **5. sıra** | `SDA` | `SCL` |

**Varyant 3 — Sadece I2C başlığı olan küçük kart.** 4 pin: `VCC, GND, SDA, SCL` (bazı kartlarda `SDA`=`SDA/RX`, `SCL`=`SCL/TX`).

> **Kritik:** `VCC` ve `GND`'yi ters bağlamak PN532'yi yakar. Kartın üzerindeki etiketi okuyamıyorsan **bağlamadan önce** multimetre ile `GND`'yi doğrula (metal ekran veya anten bobini ile süreklilik veren pin). `GND` bulunduktan sonra `VCC`, `GND`'ye göre ~0.4–0.7 V diyot düşümü veren pindir.

**Modül seçiminde dikkat:** Klon PN532 kartlarında DIP switch yerine **lehim jumper** olabilir. I2C moduna geçmek için `SEL0=1, SEL1=0` konumunu jumper ile kurman gerekir.

### E. GPS Modülü (Grove UART)

| GPS Pini | StickS3 Grove | Not |
| :--- | :--- | :--- |
| `VCC` | `EXT_5V` (Kırmızı) | Çoğu M5/u-blox GPS 5V kabul eder |
| `GND` | `GND` (Siyah) | Ortak şase |
| `GPS TX` | `G10` (Sarı, StickS3 `RX`) | Çapraz bağlantı! |
| `GPS RX` | `G9` (Beyaz, StickS3 `TX`) | Çapraz bağlantı! |

Menü doğrulama: `GPS > Config > Baudrate` (genelde `9600` veya `115200`).

---

## 4. Kritik Donanım Güvenlik Kuralları

1. **5V Geri Besleme Yasağı (`EXT_5V`):** Yazılım IR veya harici modül için `EXT_5V_EN` (`M5.Power.setExtOutput(true)`) açtığında, Grove ve Hat2 `EXT_5V` hattına cihaz dışarıdan 5V basar. Bu sırada aynı pine harici bir 5V adaptör/powerbank bağlama; PMIC ve USB güç yolu zarar görebilir.
2. **Bataryada Hoparlör Sesi (`< %75`):** 250 mAh LiPo pilden beslenirken `AW8737` 1W hoparlörü `%80–100` seste uzun süre sürmek voltaj çökmesine (brownout reboot) yol açabilir. Pil kullanımında sesi `<= %70` tut.
3. **IR Okuma Mesafesi (`>= 30 cm`) ve Hoparlör Çakışması:** Dahili IR alıcı (`G42`) çok hassastır. Kumandayı sensörün dibine sokarsan alıcı doyar ve bozuk sinyal okur; en az 30–50 cm mesafeden tut. Ayrıca IR okurken hoparlör açıksa PWM/I2S gürültüsü parazit yapabilir. BruceEvolution v0.2'de `G42` açılış gürültüsü yazılımsal settle koruması ile giderilmiştir.
4. **Rezerve Pinlere Dokunma (Wire Tools):** `Wire Tools` (JTAG Scanner, Multimeter/Continuity, Logic/GPIO) kullanırken aşağıdaki pinleri kesinlikle çıkış olarak sürme veya kısa devre testine sokma:
   - `G26..G37`: Dahili Flash ve Octal PSRAM (dokunulduğu an anlık kilitlenme/reset)
   - `G19..G20`: USB-C OTG (`D-` / `D+`)
   - `G38..G41`, `G45`: Dahili LCD ekran hatları
   - `G47..G48`: Dahili `sys_i2c` (PMIC, ses codec, IMU)
   BruceEvolution v0.2'de bu pinler Wire Tools seçim listelerinden çıkarılmıştır.
5. **OneWire / iButton Pin Uyarısı:** Varsayılan iButton pinini `G0` bırakma (`G0` boot/PMIC hattıdır). Kullanacaksan `G9` veya `G10` gibi serbest bir pine ata.

### Pin 1'i her modülde kesin bulma

Her modül kartında **pin 1** bir şekilde işaretlidir. Aşağıdaki üç yöntem, hangi modül olursa olsun yanlış bağlantıyı eler:

| Yöntem | Nasıl yapılır | Ne söyler |
| :--- | :--- | :--- |
| **Kare ped** | Kartın lehim tarafına bak. Pedlerden biri **kare**, diğerleri yuvarlak/dikdörtgen. | Kare ped = pin 1 |
| **Süreklilik testi** | Multimetre süreklilik modunda: bir prob modülün metal ekranına/anten konnektörüne, diğeri aday pinlere. | Süreklilik veren pin = `GND` |
| **Diyot testi** | Multimetre diyot modunda: kırmızı prob `GND`'ye, siyah prob aday pinlere. | ~0.4–0.7 V düşüm = `VCC` (ESD diyotu) |

> **Altın kural:** Bağlamadan önce **her zaman** ipek baskı etiketleri oku (`VCC`, `GND`, `CSN`, `SCK` …). Pozisyona göre bağlama; etiket okunmuyorsa yukarıdaki testi yap. Piyasada aynı modülün farklı fiziksel dizilimli varyantları satılıyor ve yanlış `VCC/GND` bağlamak modülü kalıcı olarak yakar.

---

## 5. Pin Ayarlarını Menüden Değiştirme (Config > Set Device pins)

Pinleri yeniden derlemeye gerek kalmadan cihazın üzerinden değiştirebilirsin. Değerler `brucePins.conf` içine MAC adresi bazında yazılır, yani aynı firmware farklı cihazlarda kendi pin haritasını saklar.

### Menüye Erişim
`Config > System Config > Advanced > Set Device pins`

> `Advanced` satırı yalnızca `Dev Mode` açıkken görünür. Dev Mode'u açmak için ana menüde son öğeye gelip `SEL` ile 5 tur at (ekranda "Dev Mode Enabled" çıkar). Kapalıysa `Config > System Config > Advanced` yerine doğrudan `Pins Setup` görünmez.

### Her Pin Menüsünün Kullanımı
| Menü | Değiştirilebilen Alanlar | Kaydetme |
| :--- | :--- | :--- |
| `CC1101 Pins` | `SCK`, `MISO`, `MOSI`, `CS`, `CE/GDO0`, `NC/GDO2` | `Save Config` |
| `NRF24 Pins` | Aynı alanlar (`CS`, `CE` ayrı) | `Save Config` |
| `SDCard Pins` | `SCK`, `MISO`, `MOSI`, `CS` | `Save Config` |
| `I2C Pins` | `SDA`, `SCL` (tek I2C çevrebirimli SoC'larda kilitli) | `Save Config` |
| `UART Pins` / `GPS Pins` / `BadUSB Pins` | `RX`, `TX` | `Save Config` |
| `Speaker Pins` | `BCLK`, `WCLK`, `DOUT`, `MCLK` | `Save Config` |
| `Mic Pins` | `Type` (PDM / I2S MSB / I2S Philips), `CLK/BCLK`, `WS`, `DATA` | `Save Config` |
| `LoRa Pins`, `ST25R3916 Pins`, `W5500 Pins` | Modülün SPI hatları | `Save Config` |

### Davranış Kuralları (v0.2)
1. **`Esc` pini değiştirmez.** Bir pin satırındayken `Esc` seni ayar menüsüne döndürür; ayar menüsündeyken `Esc` hiçbir şey kaydetmeden çıkar.
2. **`Save Config` seçilmeden hiçbir değişiklik diske yazılmaz.** Menüden `Main Menu` ile çıkmak da kaydetmez.
3. **Kaydettikten sonra modülü yeniden başlat.** SPI/I2C hatları açılışta kurulur; pin değişikliğinin etkili olması için `Config > Power > Restart` veya cihazı kapat-aç.
4. **Rezerve pinler seçilemez.** `G26..G37` (Flash/PSRAM), `G19..G20` (USB), `G38..G41`, `G45` (LCD) ve `G47..G48` (`sys_i2c`) listelerde yoktur; seçmeye çalışmak cihazı kilitleyebilir.
5. **`-1` = kullanılmıyor.** Bir alanı `-1` yapmak o hattı devre dışı bırakır (örneğin `NC/GDO2` gibi bağlanmayan pinler).
6. **Varsayılana dönüş:** `Config > System Config > Advanced > Factory Reset` tüm pin dosyasını siler; bir sonraki açılışta derleme zamanı varsayılanları (`interface.cpp`) yüklenir.

### Komut Satırından Pin Kontrolü
Seri CLI, pinleri yazmak için bir komut sunmaz (yazma yalnız menüden). Doğrulama için kullanabileceğin komutlar:

```text
settings            # mevcut yapılandırma özeti (JSON)
i2c scan            # sys_i2c hattındaki adresleri tara
wire i2c scan       # Grove I2C (G9/G10) hattını tara
wire spi flashid    # SD/CC1101/nRF24'nin paylaştığı SPI hattını test et
```

Pinleri değiştirdikten sonra `wire spi flashid` çalıştırmak, SPI hattının yeni pinlerle gerçekten çalıştığını doğrular.

---

## 6. Hızlı Sorun Giderme Matrisi

| Belirti | Olası Neden | Çözüm |
| :--- | :--- | :--- |
| **`CC1101 not found` / flat `-55 dBm` RSSI** | Gevşek kablo, yanlış `CS/GDO0`, SPI hattında parazit | `CSN=G2`, `GDO0=G3`, `SCK=G5`, `MISO=G4`, `MOSI=G6` kontrol et; diğer modülleri söküp tek başına dene |
| **`NRF24 not found` veya TX'te cihaz kapanıyor** | Beslemede kapasitör yok veya `CSN` yanlışlıkla `G7`ye takılı | `VCC–GND` arasına `10–47 µF` kapasitör ekle; `CSN=G8`, `CE=G1` bağla |
| **IR okumada açar açmaz yüzlerce sahte sinyal** | Kumanda çok yakın veya eski firmware `G42` transient hatası | BruceEvolution v0.2 kullan; kumandayı `30–50 cm` uzaktan tut |
| **IR gönderiyor ama cihazlar tepki vermiyor** | `EXT_5V` kapalı veya dahili LED yerine harici pin seçili | `IR > Config > Ir TX Pin = Default (46)` doğrula; v0.2'de `ARDUINO_M5STICK_S3` ile 5V IR boost aktiftir |
| **SD Kart görünmüyor / ara sıra düşüyor** | `CS` çakışması veya diğer SPI modülü MISO'yu tutuyor | SD `CS=G7` doğrula; `FAT32` biçimlendir; SPI kablolarını kısalt |
| **Cihaz `LittleFS full` sonrası açılışta kilitli** | Eski firmware'de `displayError` sonsuz döngüsü | BruceEvolution v0.2'de açılışta USB Seri (`COM` portu) aktiftir; `storage remove` veya `factory_reset` ile kurtar |
| **Pil yüzdesi yanlış / şarj vızıltısı** | USB takılıyken `EXT_5V` bobin sesi | BruceEvolution v0.2 şarj olurken `EXT_5V` boost'u otomatik kapatır |
