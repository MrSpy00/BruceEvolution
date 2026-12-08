# nRF24L01+ → M5StickS3 Bağlantı Rehberi

> **Diğer rehberler:** [Donanım haritası ve tüm modüller](HARDWARE-AND-WIRING.md) · [Kontrol ve menüler](CONTROLS-AND-MENUS.md) · [Derleme, flash ve kurtarma](BUILD-FLASH-RECOVERY.md) · [Hata düzeltmeleri](BUGS-AND-OPTIMIZATIONS.md)

Bu rehber, **M5StickS3** (`ESP32-S3-PICO-1-N8R8`) kartına **nRF24L01+PA+LNA** modülünü
**eksiksiz ve doğru** şekilde bağlamanı sağlar. Tüm pinler `boards/m5stack-sticks3/interface.cpp`
içindeki gerçek tanımlardan doğrulanmıştır.

> Kısa özet: `GND`→pin 1, `VCC`(3V3)→pin 13, `SCK`→2, `MISO`→4, `MOSI`→6, `CSN`(G8)→9, `CE`(G1)→7,
> `IRQ` boş. **VCC–GND arasına 10–47 µF kapasitör şart.** 5 V verme, modül yanar.

---

## 1. Doğru modülü seç

| Model | Menzil | Öneri |
| :--- | :--- | :--- |
| `nRF24L01+` (çıplak PCB, anten yok) | ~10 m | Çalışır, menzil zayıf |
| **`nRF24L01+PA+LNA`** (harici anten) | ~100 m+ | **Bunu al** — Spectrum, Jammer, Death Sweep için gerekli |

Modül **3.3 V** ile çalışır. **5 V verilirse kalıcı olarak yanar.**

---

## 2. Hat2-Bus pin numaraları

Cihaza **ekrandan** bakarken üstteki 2×8 soket:

- **Sol sütun = tek numaralar**: 1, 3, 5, 7, 9, 11, 13, 15
- **Sağ sütun = çift numaralar**: 2, 4, 6, 8, 10, 12, 14, 16
- **Pin 1** = sol üst köşe (ekrana en yakın sol pin)

| Pin | Sinyal | Pin | Sinyal |
| :---: | :--- | :---: | :--- |
| **1** | `GND` | **2** | `G5` (`SCK`) |
| **3** | `EXT_5V` ⚠️ | **4** | `G4` (`MISO`) |
| **5** | `G0` ⚠️ | **6** | `G6` (`MOSI`) |
| **7** | `G1` (`CE`) | **8** | `G7` (SD CS) |
| **9** | `G8` (`CSN`) | **10** | `G43` (PN532 CS) |
| **11** | `BAT` ⚠️ | **12** | `G44` |
| **13** | `3V3` ✅ | **14** | `G2` (CC1101 CS) |
| **15** | `5V_IN` ⚠️ | **16** | `G3` (CC1101 GDO0) |

⚠️ = nRF24'e bağlanmaz.

---

## 3. Bağlantı tablosu

| nRF24 Pini | StickS3 GPIO | Hat2 Pin No | Kablo rengi (öneri) |
| :--- | :--- | :---: | :--- |
| `GND` | `GND` | **1** | Siyah |
| `VCC` | `3V3` | **13** | Kırmızı |
| `SCK` | `G5` | **2** | Sarı |
| `MISO` | `G4` | **4** | Yeşil |
| `MOSI` | `G6` | **6** | Mavi |
| `CSN` | `G8` | **9** | Turuncu |
| `CE` | `G1` | **7** | Mor |
| `IRQ` | — | — | Bağlanmaz |

Kablo renkleri tamamen keyfîdir; elektriksel anlamı yoktur.

---

## 3.1. Modülün üzerindeki fiziksel pin dizilimi

Modülün 8 pini **2 sıra × 4 sütun** dizilir (tek sıra değil). Anten yukarıda, modülün parçaların olduğu yüzü sana dönük ve pinler aşağı doğru bakarken:

```
              ┌──── anten ────┐
                 ↑ üst sıra (antene en yakın)
   1 GND   2 VCC   3 CE   4 CSN     ← sol → sağ
   5 SCK   6 MOSI  7 MISO 8 IRQ     ← alt sıra (antenden uzak)
              └──── alt kenar ────┘
```

| Sıra | 1. pin (en sol) | 2. pin | 3. pin | 4. pin (en sağ) |
| :--- | :--- | :--- | :--- | :--- |
| **Üst sıra** (antene en yakın) | **1** `GND` | **2** `VCC` | **3** `CE` | **4** `CSN` |
| **Alt sıra** (antenden uzak) | **5** `SCK` | **6** `MOSI` | **7** `MISO` | **8** `IRQ` |

Yani: **en sol üst = 1 (GND)**, **en sağ alt = 8 (IRQ)**. Üst sıra 1-2-3-4, alt sıra 5-6-7-8.

Bu numaralandırma Nordic'in resmî `nRF24L01+ Reference Module` (`J1` konnektör) tablosuyla birebir aynıdır:
`1 GND, 2 VDD, 3 CE, 4 CSN, 5 SCK, 6 MOSI, 7 MISO, 8 IRQ`.

**Pin 1'i kesin olarak bulmanın iki yolu:**

1. **Kare lehim pedi:** Pin 1'in (`GND`) pedi **kare**, diğer yedi ped yuvarlak/dikdörtgendir. Üst sıradaki en soldaki pindir.
2. **Multimetre süreklilik testi:** Cihaz kapalıyken modülün metal ekranına (veya anten konnektörünün dış metaline) bir prob, pinlere diğer probu değdir. **Süreklilik veren pin `GND` = pin 1**'dir. Bu test yanlış bağlantıyı kesin olarak eler.
   Bu iki testi ters tutarsan (modülü arkadan bakarak bağlarsan) sol-sağ aynalanır; **her zaman yukarıdaki iki testle pin 1'i doğrula.**

> ⚠️ **Yaygın yanlış:** Bazı topluluk görselleri pinleri `GND, VCC, SCK, MISO, MOSI, CSN, CE, IRQ` gibi **işlev sırasına** göre dizer. Bu fiziksel dizilim değildir; `VCC` ile `GND`'yi ters bağlamana yol açar. Fiziksel sıra yukarıdaki tablodur.

---

## 4. Şema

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

---

## 5. Adım adım takma

1. **Cihazı kapat.** USB'yi çıkar, batarya düğmesiyle kapat.
2. **Hat2 pin 1'i bul** (sol üst köşe).
3. **GND'yi bağla** (pin 1).
4. **Kapasitörü lehimle:** eksi bacak → GND, artı bacak → modül VCC bacağı.
   Lehim noktası modül üzerinde, kablo üzerinde değil. Kablo mümkünse 0 mm.
5. **VCC'yi bağla** (pin 13 / 3V3).
6. **SPI hatları:** SCK → pin 2, MISO → pin 4, MOSI → pin 6.
7. **Kontrol pinleri:** CSN → pin 9, CE → pin 7.
8. **IRQ'yu boş bırak.**
9. **Kısa devre kontrolü:** Multimetre ile 3V3–GND arasını ölç. 0 Ω ise bağlantıda hata var, açma.
10. **Cihazı aç.**

---

## 6. Kapasitör: en sık arıza nedeni

PA+LNA modül TX anında ani akım çeker. Besleme pinlerine **en yakın** noktaya
**10–47 µF** kondansatör lehimlenmezse:

- `NRF24 not found` / `NRF24 module not detected`
- TX sırasında brownout reset (cihaz kendini yeniden başlatır)
- Spectrum grafiği donar veya sıfır çizgisi kalır

| Tip | Değer | Not |
| :--- | :--- | :--- |
| Elektrolitik | 10–47 µF | Kısa bacak (−) → GND, uzun bacak (+) → VCC |
| **Seramik** | **10 µF** | **En pratik** — polarite yok, tepki hızı daha iyi |
| Tantal | 10 µF | Polarite var, dikkat |

Kapasitörü **modül üzerindeki VCC/GND bacaklarına** lehimle, kabloya değil. Kablo ile
kapasitör arasındaki her mm, TX anındaki ani akımı emme yeteneğini düşürür.

---

## 6.1. Kapasitörsüz kullanım — `Power profile` (v0.2)

**Kondansatörün yoksa modül yine de çalışır.** v0.2, nRF24 menüsüne kalıcı bir güç profili seçeneği ekler:

```
NRF24 > Power: Capacitor ok      ← varsayılan, PA_MAX, tam hız
NRF24 > Power: No capacitor      ← düşük güç, güvenli çalışma
```

`NRF24` menüsünü **ilk kez** açtığında cihaz sana bir kez sorar, cevabı `/bruce.conf` içine kaydeder ve bir daha sormaz. İstediğin zaman `NRF24 > Power: ...` satırından değiştirebilirsin.

| | `Capacitor ok` | `No capacitor` |
| :--- | :--- | :--- |
| TX gücü | `RF24_PA_MAX` (~+20 dBm) | `RF24_PA_LOW` (~+5 dBm) |
| Jammer kanal beklemesi | 1 ms | 6 ms |
| BLE hop aralığı | 100 ms | 180 ms |
| Taşıyıcı açılış settle | yok | 8 ms |
| Beklenen menzil | ~100 m+ | ~5–15 m |
| Brownout riski | kapasitörle yok | en aza indirilir |

**Nasıl çalışır:** PA+LNA yükselteci TX anında tepe akım çeker. Kapasitör bu darbeyi emer; yoksa 3V3 rayı çöker ve ESP32 brownout reset atar. `No capacitor` profili darbe genliğini düşürür, darbeler arasını açar ve ilk taşıyıcıyı yavaş başlatır.

**Otomatik kurtarma:** Modül TX sırasında SPI hattından düşerse jammer döngüsü 2 saniyede bir `isChipConnected()` kontrolü yapar ve `nrf24RecoverAfterBrownout()` ile radyoyu yeniden başlatır. Cihazı yeniden başlatman gerekmez.

**Doğrulama:** `NRF24 > NRF Jammer` ekranında `POWER: Low (no cap)` satırı görünür.

### Jammer çalışırken anlık güç değişimi

Menüden çıkmadan, saldırıyı durdurmadan güç profilini değiştirebilirsin:

| Tuş | İşlev |
| :--- | :--- |
| `Sel` (tek basış) | Hop modunu değiştirir (Sequential ↔ FHSS) |
| **`Sel` (hızlı çift basış, <400 ms)** | **Güç profilini anında değiştirir** ve taşıyıcıyı yerinde yeniden kurar |

Çift basışta tek basışın hop değiştirmesi **ertelenir**, böylece çift basış yan etki bırakmaz. Ekrandaki `POWER:` satırı anında güncellenir. Cihazı yeniden başlatmak, menüden çıkmak veya saldırıyı durdurmak gerekmez.

Seri CLI'den:

```sh
evo_nrf status          # nrf24 profile: capacitor | pa=MAX hop=1ms
evo_nrf nocap           # PA_LOW'a geçer ve kalıcı yazar
evo_nrf cap             # tam güce döner
```

> Bu bir **geçici çözümdür**. Tam güç ve kararlılık için 10 µF seramik kondansatör hâlâ önerilir; profil, kapasitörünü henüz edinmemiş kullanıcının cihazı hiç kullanamaması yerine düşük güçle çalıştırmasını sağlar.

---

## 7. Kablo ve parazit kuralları

Cihazın kendi `nrf_info()` ekranı bunu açıkça uyarır:

> *"This device is VERY sensible to noise, so long wires or passing near VCC line
> can make things go wrong."*

- Her kablo **en fazla 10 cm**, ideal **5 cm**.
- `SCK`, `MISO`, `MOSI` kablolarını **VCC kablosunun yanından geçirme**.
- Kabloları birbirine dolama.
- Modülü cihazın metal parçalarına değdirme.

---

## 8. Doğrulama

### Menüden

| Yol | Beklenen sonuç |
| :--- | :--- |
| `NRF24 > Spectrum` | Grafik hareket eder |
| `NRF24 > Jammer` | Kanal numarası artar, `Any key stops` |
| `BLE > BLE Death Attack > Sweep` | `Carrier bursts` sayacı artar |

### Seri CLI'den (`115200 8N1`)

```sh
# Modülü test et
evo_ble_death sweep 10
# Beklenen: [DEATH] carrier bursts=49   [DEATH] done

# Modül yoksa/hata varsa
evo_ble_death sweep 10
# Beklenen: [DEATH] SWEEP needs an NRF24 module (not detected)

# Pin, SPI hızı (2 MHz), bit-bang MISO pull-up ve kayıt teşhisi için:
evo_nrf diag
```

> **`evo_nrf diag` nasıl okunur?** (v0.4'dan itibaren şu satırları da basar)
> - `HAT2 EXT_5V: OFF`: nRF24'ün beslenmesi gereken hat **`3V3` (pin 13)**, `EXT_5V` (pin 3) değil. Teşhis bu hattın durumunu **sadece raporlar, asla açmaz** — 5 V modülü yakar.
> - `MISO idle level (pull-up): 1`: `G4` gerçekten ölçülür (eski sürüm `digitalRead()`'i pin modu atamadan çağırdığı için her zaman `0` yazıyordu, kanıt değildi). `0` = hat toprağa çekili; `1` = hat boşta.
> - `bitbang: misoIn=0 misoPullup=0`: `G4 (MISO)` harici olarak LOW'a çekili (3.3 V ulaşmıyor, 2×4 sırası ters ya da modül arızalı). 3 ms pull-up beklemesiyle ölçülür.
> - `bitbang: misoIn=1 misoPullup=1 misoPulldn=0 | ST=0x00 ...`: **besleme yok.** MISO, CSN asserted iken `0x00`'a kenetli ve her iki pull ile de oynak değil; bu, GND bağlı ama `3V3` bağlı değilken olan şeydir (iç ESD diyodu üzerinden GND'ye çekilir).
> - `bitbang: misoIn=1 misoPullup=1 misoPulldn=0 | ST=0xFF ...`: hat boşta; modül hiç sürülmüyor (CSN temas etmiyor olabilir).
> - `pin levels: CS(G8)=1 CE(G1)=0`: CSN idle HIGH ve CE idle LOW olmalı. CS sürekli 0 görünüyorsa hat kısa devredir.
> - `raw@2000kHz STATUS=0x0E ... nrf_start=OK isChipConnected=yes`: Donanım ve 2 MHz SPI bağlantısı doğrulandı.
> - `isPVariant=n/a`: yalnızca `isChipConnected=no` iken görünür. Ölü MISO hattında iki FEATURE okuması da `0x00` dönüp eşit olduğu için eskiden yanlışlıkla `yes` yazıyordu; artık modül yanıt vermiyorsa varyant iddia edilmez.

### Ölçülmüş referans sonuç (v0.4, modül bağlı, kapasitör yok)

```text
NRF24 pins: SCK=5 MISO=4 MOSI=6 CS=8 CE=1
HAT2 EXT_5V: OFF (nRF24 must be powered from 3V3 pin 13)
MISO idle level (pull-up): 1
bitbang: misoIn=1 misoPullup=1 | ST=0xFF CFG=0xFF AW=0xFF -> wr0C/rd=0xFF (ST=0xFF)
raw@2000kHz STATUS=0xFF CONFIG=0xFF EN_AA=0xFF SETUP_AW=0xFF RF_SETUP=0xFF
nrf_start=FAIL isChipConnected=no isPVariant=n/a
```

Okunuşu: MISO, CSN asserted iken `0x00`'a kenetli ve pull-down ile de oynamıyor → **modül
MISO'yu sürümüyor ve beslemesi yok.** Bu **yazılım sorunu değildir.** Sırasıyla kontrol et: `3V3`
gerçekten geliyor mu (pin **13**, multimetre ile ölç), `GND` ortak mı (pin **1**), `CSN=G8` (pin **9**) ve
`SCK=G5` (pin **2**) jumperları oturmuş mu, modülün 2×4 başlığı ters mi takıldı.

> Bu satırlar iki kez yanlış teşhis verdi: eski sürüm `misoPullup=0` yazıyordu çünkü
> `digitalRead()` pin modu atanmadan çağrılıyordu. Sonra `misoPullup=1` "hat sağlıklı" diye
> okundu, oysa tek başına pull-up **modül yok** ile **sağlıklı boşta hat** arasında ayrım yapamaz.
> Artık pull-down ve CS/CE seviyeleri de ölçülüyor.

### Donanım seviyesinde

Modül çalışıyorsa CE pini TX sırasında ~3.3 V'tan ~0 V'a düşer. Multimetre ile
`G1` (CE) üzerinde ölçebilirsin.

---

## 9. Sık yapılan hatalar

| Hata | Sonuç | Doğrusu |
| :--- | :--- | :--- |
| **CSN'yi G7'ye takmak** | Modül görünmez, SD kart bozulur | **CSN = G8 (pin 9)** |
| **G0'a (pin 5) takmak** | Boot/strapping bozulur, cihaz açılmaz | G0'a hiçbir şey takma |
| **5 V vermek** | Modül kalıcı yanar | Yalnızca **pin 13 (3V3)** |
| **Kapasitörü kabloya lehimlemek** | TX brownout devam eder | Modül bacaklarına lehimle |
| **50 cm jumper kullanmak** | MISO parazit, `not found` | ≤10 cm |
| **IRQ'yu bağlamak** | Çoğu durumda zararsız | Boş bırak |

---

## 10. Diğer modüllerle birlikte kullanım

SD kart, CC1101, nRF24 ve PN532 **aynı SPI hattını** (`G5`/`G4`/`G6`) paylaşır.
Her birinin `CS` pini farklı olduğu için aynı anda takılabilirler:

| Modül | CS pini | Hat2 pin |
| :--- | :---: | :---: |
| SD Kart | `G7` | 8 |
| CC1101 | `G2` | 14 |
| **nRF24** | **`G8`** | **9** |
| PN532 | `G43` | 10 |

İlk kurulumda **tek tek takıp doğrula**. Bir arıza çıktığında hangi modülden
geldiği anlaşılır.

---

## 11. Kenar durumları

**Q: nRF24 bulundu ama Spectrum düz bir çizgi.**
A: CE pini (G1) gevşek veya modül 3.3 V'ta yeterli akım alamıyor. Kapasitörü büyüt
(47 µF) ve CE kablosunu kısalt.

**Q: Death Sweep çalışıyor ama BLE cihazları etkilenmiyor.**
A: nRF24'ün çıkış gücü 0 dBm (PA+LNA ile ~20 dBm). 2.4 GHz bandında BLE aynı anda
atlıyor; etki mesafesi 1-3 m'dir. Yakın test et.

**Q: Modül bazen bulunuyor bazen bulunmuyor.**
A: Besleme kararsız. Kapasitör + kısa kablo + sağlam GND.

**Q: nRF24 ile SD kartı aynı anda kullanınca biri gidiyor.**
A: SPI hattında parazit. Kabloları kısalt, modülleri fiziksel olarak ayır.

**Q: Kondansatörüm yok, modül hiç çalışmıyor / cihaz TX'te reset atıyor.**
A: `NRF24 > Power: No capacitor` profilini seç. Bu profil TX gücünü düşürür, darbeler
arasını açar ve modül düşerse otomatik kurtarma yapar. Menzil ~5–15 m'ye iner ama
cihaz reset atmaz. Kalıcı çözüm 10 µF seramik kapasitördür.

**Q: `Power: No capacitor` seçtim, jammer zayıf.**
A: Beklenen davranış — `RF24_PA_LOW` (~+5 dBm) kullanılıyor. Hedefe yaklaş veya
10 µF seramik kondansatör ekleyip `Power: Capacitor ok`'a dön.

**Q: Kapasitör lehimledim, hangi profili seçmeliyim?**
A: `Power: Capacitor ok`. Bu varsayılandır; tam güç ve en hızlı atlama.

---

## 12. Özet kontrol listesi

- [ ] `nRF24L01+PA+LNA` modül (antenli)
- [ ] 10 µF seramik veya 10–47 µF elektrolitik kapasitör *(yoksa `Power: No capacitor` profili)*
- [ ] ≤10 cm jumper kablolar
- [ ] **Pin 1 doğrulandı** (kare ped veya multimetre süreklilik testi)
- [ ] GND → pin 1
- [ ] VCC → pin 13 (3V3, **5V değil**)
- [ ] SCK → pin 2, MISO → pin 4, MOSI → pin 6
- [ ] CSN → pin 9 (G8), CE → pin 7 (G1)
- [ ] IRQ boş
- [ ] Kapasitör modül bacaklarına lehimli
- [ ] 3V3–GND kısa devre yok
- [ ] `NRF24 > Power` profil seçildi (kapasitör durumuna göre)
- [ ] `NRF24 > Spectrum` grafiği hareket ediyor
- [ ] `evo_ble_death sweep 10` → `carrier bursts` artıyor
