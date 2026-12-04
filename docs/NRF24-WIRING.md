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
```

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

---

## 12. Özet kontrol listesi

- [ ] `nRF24L01+PA+LNA` modül (antenli)
- [ ] 10 µF seramik veya 10–47 µF elektrolitik kapasitör
- [ ] ≤10 cm jumper kablolar
- [ ] GND → pin 1
- [ ] VCC → pin 13 (3V3, **5V değil**)
- [ ] SCK → pin 2, MISO → pin 4, MOSI → pin 6
- [ ] CSN → pin 9 (G8), CE → pin 7 (G1)
- [ ] IRQ boş
- [ ] Kapasitör modül bacaklarına lehimli
- [ ] 3V3–GND kısa devre yok
- [ ] `NRF24 > Spectrum` grafiği hareket ediyor
- [ ] `evo_ble_death sweep 10` → `carrier bursts` artıyor
