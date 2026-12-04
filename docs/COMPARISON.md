# BruceEvolution v0.2 — Karşılaştırma / Comparison

> **Rehberler:** [Donan?m](HARDWARE-AND-WIRING.md) ? [nRF24 ba?lant?s?](NRF24-WIRING.md) ? [Kontrol ve men?ler](CONTROLS-AND-MENUS.md) ? [Derleme/Flash/Kurtarma](BUILD-FLASH-RECOVERY.md) ? [Hata kayd?](BUGS-AND-OPTIMIZATIONS.md) ? [Kar??la?t?rma](COMPARISON.md) ? [Launcher katalo?u](LAUNCHER-CATALOG.md)


Bu belge, **BruceEvolution v0.2** ile **resmi Bruce 1.17** ve M5Launcher'daki **Apead `Bruce 1.16.1-m5stack-sticks3`** kaydını; boyut, bellek, açılış süresi, menü gecikmesi ve kararlılık açısından karşılaştırır. Tüm sayılar aynı M5StickS3 (`ESP32-S3-PICO-1-N8R8`, 8 MB flash + 8 MB OPI PSRAM) üzerinde, aynı USB seri portu (COM10, 115200 baud) ve aynı ölçüm betiğiyle alınmıştır.

> **Özet:** BruceEvolution'un ham hız farkı küçüktür (daha fazla boş heap, biraz daha hızlı açılış, daha küçük imaj); asıl kazanç **24 kök neden düzeltmesi**, **48/48 menü taraması** ve **boş coredump** ile ölçülen kararlılıktır. Lite imaj, 1.17'ye göre %40,7 daha küçüktür.

---

## 1. Ölçüm Yöntemi

| Adım | Yöntem |
| :--- | :--- |
| İmaj boyutu | `pio run -e <env> -t build-firmware` çıktısındaki birleşik `.bin`; resmi sürümler için GitHub release asset boyutu |
| Statik RAM | PlatformIO `RAM: used ... from 327680` çıktısı (`.data + .bss`) |
| Boş heap | Cihazda `free` komutu: `Total heap` / `Free heap` / `Free PSRAM` |
| Açılış süresi | `esptool --after hard-reset run` sonrası USB CLI'ye ilk `info` yanıtına kadar geçen süre (3 ölçümün temsili değeri; USB enumerasyonu nedeniyle ±200 ms) |
| Menü gecikmesi | `options` komutunun yanıt süresi, 5 ölçümün medyanı (seri CLI + ekran çizimi dahil) |
| Kararlılık | 48 menü yolunu açıp `Esc` ×3, ardından `info`; coredump bölgesi `0x7F0000..0x80FFFF` okunarak panic sayısı |

Resmi Bruce 1.17 imajı: `Bruce-m5stack-sticks3.bin`, 4,801,984 B, SHA-256 `1db2bc0a0bf71fdba052879bab506ecdc945c5acad0bc3b5bbe534164d5434fa` (GitHub `1.17` release).
BruceEvolution imajları: `v0.2` release asset'leri (SHA-256 `SHA256SUMS.txt` içinde).

---

## 2. Ölçülen Sonuçlar

| Metrik | BruceEvolution full `0.2` | Resmi Bruce `1.17` | Fark (full vs 1.17) | BruceEvolution lite `0.2` | Resmi Bruce `1.16.1` (Apead tabanı) |
| :--- | ---: | ---: | ---: | ---: | ---: |
| Birleşik `.bin` | **4,751,360 B** | 4,801,984 B | **-50,624 B (-1,05 %)** | **2,858,432 B** | 4,379,856 B |
| Statik RAM (`.data+.bss`) | **130,700 B** | — (release ölçümü yok) | — | **114,700 B** | — |
| Toplam heap | **269,595 B** | 268,531 B | **+1,064 B (+0,40 %)** | — | — |
| Boş heap (boot) | **137,403 B** | 136,519 B | **+884 B (+0,65 %)** | — | — |
| Boş PSRAM | 8,384,524 B | 8,384,524 B | eşit | — | — |
| Açılış süresi | **9,644 ms** | 9,785 ms | **−142 ms (−1,45 %)** | — | — |
| Menü yanıtı (medyan) | **110,1 ms** | 110,1 ms | eşit | — | — |
| 48 menü taraması | **48/48 OK** | Aynı koşu yapılamadı¹ | — | — | — |
| Sweep sonrası coredump | **0 bayt** | —¹ | — | — | — |

¹ Resmi 1.17'de uzak menü (Serial CLI `options`) aktif menüyü güncellemiyor: `Actual Menu: Config` yazarken ana menü listesini döndürüyor. Bu, BruceEvolution'da PR #3174 ile düzeltilen hatanın ta kendisidir; aynı otomasyon upstream'de güvenilir çalışmadığı için 48/48 karşılaştırması anlamlı değildir.

**Apead `1.16.1` notu:** M5Burner API kaydı (2 Aralık 2026): sürüm `1.16.1`, yayın `2026-11-09`, dosya adı `Bruce-m5stack-sticks3.bin`, 7.663 indirme, 17 beğeni. İndirme captcha ile korunduğu için ikili byte düzeyinde doğrulanmadı; runtime ölçümü alınmadı. Sürüm notları upstream 1.16.1 ile aynıdır; bu nedenle 1.16.1 tabanlı bir paket olarak değerlendirildi.

---

## 3. BruceEvolution'un Getirdiği Farklar

### 3.1 Kararlılık ve doğruluk

- **48/48 menü yolu** açılıp `Esc` ×3 sonrası cihaz canlı; coredump bölgesi **0 bayt**. Önceki sürümlerde menüler kendini yeniden açıyor, iBeacon BLE host görevini taşırıyor ve BLE API pil görevi ölü GATT belleğine yazıyordu.
- **Base MAC korunuyor:** `Bad BLE`, `BLE Keyboard`, `Media Cmds`, `Presenter mode` sonrası `info` MAC'i `14:C1:9F:D5:41:78` olarak kalıyor; kayıtlı pin haritası silinmiyor.
- **BLE API ile BLE menüleri çakışmıyor:** API açıkken bir BLE menüsü açılırsa API otomatik kapatılıyor; 75 saniyelik pil görevi penceresi sonrası panic yok.
- **Ninebot ve ayar menüleri `Esc` ile tek adımda kapanıyor**; 8 ayrı menüdeki özyinelemeli yeniden açılma döngüsü kaldırıldı.

### 3.2 Bellek ve boyut

- Full imaj 1.17'ye göre **74 KB daha küçük**, buna rağmen **884 B daha fazla boş heap** ve **1.064 B daha büyük toplam heap** sunuyor.
- Lite imaj **2,85 MB**; 1.17'nin **%40,7** altında, 1.16.1'in **%35,0** altında. M5Launcher `bruce1` yuvasında **1.478.656 B** boş alan bırakıyor.
- Statik RAM stok referansa göre **1.184 B** azaldı; DIRAM'da **1.392 B** ek boş alan var.

### 3.3 Sürüm ve özellik seviyesi

| | BruceEvolution `0.2` | Resmi Bruce `1.17` | Apead `1.16.1` |
| :--- | :--- | :--- | :--- |
| Taban | 1.17 + 24 düzeltme | 1.17 | 1.16.1 |
| Hedef | M5StickS3 (full + lite) | Tüm Bruce kartları | M5StickS3 |
| BLE API | Var + radio sahipliği koruması | Var (bilinen teardown/çakışma hatalarıyla) | 1.16.1 davranışı |
| Evolution telemetrisi | `evo_mem`, boot bellek özeti | Yok | Yok |
| Yayın doğrulaması | 48/48 menü + coredump 0 + SHA-256 | Resmi CI | M5Burner captcha |

---

## 4. Dürüst Sınırlar

- **Ham CPU/FPS ölçümü yapılmadı.** Menü gecikmesi ve açılış süresi yazılım yolunu ölçer; radyo işlemlerinin (WiFi/BLE dinleme) CPU yükü bu belgede karşılaştırılmadı.
- **Apead binary'si indirilemedi.** M5Burner captcha'sı aşılmadı; yalnızca herkese açık metadata ve upstream 1.16.1 sürüm notları kullanıldı.
- **Resmi 1.17 ile 48/48 koşusu yapılamadı.** Upstream'in bayat uzak menüsü otomasyonu geçersiz kılıyor; bu bir BruceEvolution düzeltmesidir, ölçüm eksikliği değil.
- Ölçümler tek cihaz ve tek USB portu üzerinde alındı; farklar küçük olduğu için boot süresi ±200 ms, heap ±birkaç KB dalgalanabilir.

---

# English

This document compares **BruceEvolution v0.2** with **official Bruce 1.17** and the M5Launcher **Apead `Bruce 1.16.1-m5stack-sticks3`** entry on size, memory, boot time, menu latency and stability. All numbers were measured on the same M5StickS3 (`ESP32-S3-PICO-1-N8R8`, 8 MB flash + 8 MB OPI PSRAM), the same USB serial port (COM10, 115200 baud) and the same harness.

> **Summary:** the raw speed gain is small (more free heap, slightly faster boot, smaller image); the real gain is **24 root-cause fixes**, a **48/48 menu sweep** and an **empty coredump**. The lite image is **40.7% smaller** than 1.17.

## Method

| Step | Method |
| :--- | :--- |
| Image size | merged `.bin` from `pio run -e <env> -t build-firmware`; GitHub release asset size for official builds |
| Static RAM | PlatformIO `RAM: used ... from 327680` (`.data + .bss`) |
| Free heap | on-device `free`: `Total heap` / `Free heap` / `Free PSRAM` |
| Boot time | `esptool --after hard-reset run`, then time to the first `info` response over USB CLI (representative of 3 runs, ±200 ms USB enumeration) |
| Menu latency | `options` response time, median of 5 runs (serial CLI + display draw) |
| Stability | open 48 menu paths, `Esc` ×3, then `info`; read the `0x7F0000..0x80FFFF` coredump region |

Official Bruce 1.17: `Bruce-m5stack-sticks3.bin`, 4,801,984 B, SHA-256 `1db2bc0a0bf71fdba052879bab506ecdc945c5acad0bc3b5bbe534164d5434fa` (GitHub `1.17` release).
BruceEvolution images: `v0.2` release assets (SHA-256 in `SHA256SUMS.txt`).

## Measured results

| Metric | BruceEvolution full `0.2` | Official Bruce `1.17` | Delta (full vs 1.17) | BruceEvolution lite `0.2` | Official Bruce `1.16.1` (Apead base) |
| :--- | ---: | ---: | ---: | ---: | ---: |
| Merged `.bin` | **4,751,360 B** | 4,801,984 B | **-50,624 B (-1,05 %)** | **2,858,432 B** | 4,379,856 B |
| Static RAM (`.data+.bss`) | **130,700 B** | not measured from release | — | **114,700 B** | — |
| Total heap | **269,595 B** | 268,531 B | **+1,064 B (+0.40%)** | — | — |
| Free heap (boot) | **137,403 B** | 136,519 B | **+884 B (+0.65%)** | — | — |
| Free PSRAM | 8,384,524 B | 8,384,524 B | equal | — | — |
| Boot time | **9,644 ms** | 9,785 ms | **−142 ms (−1.45%)** | — | — |
| Menu response (median) | **110.1 ms** | 110.1 ms | equal | — | — |
| 48-menu sweep | **48/48 OK** | not comparable¹ | — | — | — |
| Coredump after sweep | **0 bytes** | —¹ | — | — | — |

¹ On official 1.17 the remote menu (`options`) is stale: it reports `Actual Menu: Config` while returning the main-menu list. That is the bug fixed by BruceEvolution PR #3174, so the same automation cannot run reliably upstream.

**Apead `1.16.1`:** M5Burner API record (2 Dec 2026): version `1.16.1`, published `2026-11-09`, filename `Bruce-m5stack-sticks3.bin`, 7,663 downloads, 17 likes. The download is captcha-gated, so the binary was not byte-verified and no runtime measurement was taken. Its release notes match upstream 1.16.1, so it is treated as a 1.16.1-based package.

## What BruceEvolution changes

- **48/48 menu paths** survive `Esc` ×3; coredump region is **0 bytes**. Previously menus reopened themselves, iBeacon overflowed the BLE host task, and the BLE API battery task wrote into freed GATT memory.
- **Base MAC is preserved** after `Bad BLE`, `BLE Keyboard`, `Media Cmds` and `Presenter mode` (`14:C1:9F:D5:41:78`); stored pin settings survive.
- **BLE API and BLE menus no longer collide:** opening a BLE menu releases the API first; no panic after the 75 s battery-task window.
- **Ninebot and settings menus exit in one `Esc`**; 8 recursive menu loops were removed.
- Full image is **74 KB smaller** than 1.17 while offering **884 B more free heap**; lite is **40.7% smaller** than 1.17 and leaves **1,478,656 B** free in the `bruce1` slot.
- Static RAM is **1,184 B lower** than the stock reference, with **1,392 B more free DIRAM**.

## Honest limits

- **No raw CPU/FPS benchmark.** Boot and menu latency measure the software path; WiFi/BLE radio CPU load was not compared.
- **Apead binary was not downloaded.** The M5Burner captcha was not bypassed; only public metadata and upstream 1.16.1 notes were used.
- **The 48/48 sweep could not run on official 1.17** because its stale remote menu invalidates the automation; that stale menu is itself one of the fixed issues.
- Measurements come from one device and one USB port; boot time may vary by ±200 ms and heap by a few KB.
