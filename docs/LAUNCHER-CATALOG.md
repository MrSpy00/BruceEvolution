# Launcher Kataloğuna Ekleme (`catalog.html`)

> **Rehberler:** [Donan?m](HARDWARE-AND-WIRING.md) ? [nRF24 ba?lant?s?](NRF24-WIRING.md) ? [Kontrol ve men?ler](CONTROLS-AND-MENUS.md) ? [Derleme/Flash/Kurtarma](BUILD-FLASH-RECOVERY.md) ? [Hata kayd?](BUGS-AND-OPTIMIZATIONS.md) ? [Kar??la?t?rma](COMPARISON.md) ? [Launcher katalo?u](LAUNCHER-CATALOG.md)


Bu belge, BruceEvolution'ın **M5Launcher** cihaz içi kataloğunda (`https://bmorcelli.github.io/Launcher/catalog.html`) listelenmesi için gereken her adımı anlatır. Katalog, M5Burner/LauncherHub altyapısı üzerinden çalışır; GitHub'a dosya eklemek yetmez.

### English summary

- The Launcher catalog reads `https://api.launcherhub.net/giveMeTheList`; entries use the M5Burner `firmwareId`/`versionId` and a `merged` install type.
- Prepare a 320×320 PNG cover (<200 KB), the `0.2` merged binary and a one-line description; upload through the LauncherHub/M5Burner submission flow.
- Do not publish a new version by editing the catalog JSON; create a version in LauncherHub and let the catalog pick it up.
- The full Turkish walkthrough, API fields, contacts and update procedure follow below.

---

## 1. Katalog nasıl çalışıyor

`catalog.html` sayfası kendi içinde liste tutmaz. Tarayıcıda iki API'yi çağırır:

```js
const API_URL         = "https://api.launcherhub.net/giveMeTheList";
const DEVICES_API_URL = "https://api.launcherhub.net/devices";
```

- `devices` → cihaz kategorileri ve firmware sayıları (`sticks3`: 210 firmware, 325 sürüm).
- `giveMeTheList` → 2.487 firmware kaydı. Her kayıt şu yapıda:

```json
{
  "fid": "1897200000000002734",
  "name": "Bruce 1.16.1-m5stack-sticks3",
  "description": "…",
  "cover": "https://m5burner-cdn.m5stack.com/cover/….jpg",
  "category": "sticks3",
  "esp": "s3",
  "author": "Apead",
  "github": "https://github.com/BruceDevices",
  "download": 7660,
  "star": 0,
  "versions": [
    {
      "version": "1.16.1",
      "published_at": "2026-02-04",
      "file": "https://m5burner.oss-cn-shenzhen.aliyuncs.com/firmware/….bin",
      "install": { "format": "merged" }
    }
  ]
}
```

Yani listelenmek için **LauncherHub veritabanında bir kayıt** açılması ve `.bin` dosyasının **M5Burner CDN'ine** yüklenmesi gerekir.

`install.format` alanı bizim durumumuzda **`merged`** olmalı: birleşik `.bin` (bootloader + partition + app) `0x0` adresine yazılır. `-t build-firmware` hedefi tam olarak bunu üretiyor.

---

## 2. Ekleme yolları (tercih sırasıyla)

### Yol A — M5Burner üzerinden (kullanıcı hesabı, en hızlı)

1. <https://m5burner.m5stack.com/> adresine M5Stack hesabıyla giriş yap.
2. **Share / Publish** bölümüne git ve yeni firmware kaydı oluştur.
3. Doldurulacak alanlar:

| Alan | Değer |
| :--- | :--- |
| **Name** | `BruceEvolution v0.2 (M5StickS3)` |
| **Category / Device** | `sticks3` |
| **ESP** | `s3` |
| **Author** | `MrSpy00` |
| **GitHub** | `https://github.com/MrSpy00/BruceEvolution` |
| **Description** | Bruce 1.17 tabanlı, kaynak koddan derlenen StickS3 firmware'i. Menü kilitlenmeleri, BLE API çökmesi ve pin hataları giderildi. Tam (`4.7 MB`) ve M5Launcher uyumlu lite (`2.7 MB`) profiller. |
| **Cover** | 320×320 PNG (aşağıdaki bölüme bakın) |
| **Version** | `0.2` |
| **File** | `BruceEvolution-m5stack-sticks3.bin` (release asset) |
| **Install format** | `merged` |

4. Kayıt onaydan geçtikten sonra `giveMeTheList` yanıtında görünür ve Launcher uygulamasında aramada çıkar. Yayın gecikmesi tipik olarak saatler mertebesindedir; CDN'e yükleme anında olur.

### Yol B — LauncherHub API (doğrudan, hesap gerektirmez)

API dokümantasyonu: <https://api.launcherhub.net/> — kayıt uç noktası ve kimlik doğrulama şeması burada tanımlı. Bu yol, M5Burner hesabı olmadan kayıt açmak istiyorsan kullanılır. `.bin` dosyası yine M5Burner CDN'ine yüklenmek zorundadır; `file` alanı rastgele bir URL'yi kabul etmez.

### Yol C — Katalog deposuna PR (yalnız web sayfası değişikliği)

`bmorcelli/Launcher` deposu katalog sayfasının **JavaScript'ini** barındırır (`assets/js/catalog.js`), veriyi değil. Buraya PR atmak listeye kayıt eklemez; yalnız sayfa davranışını değiştirir. Kayıt için A veya B gerekir.

---

## 3. Kime ulaşmalı

| Kanal | Ne için |
| :--- | :--- |
| **Bruce Discord** — <https://discord.gg/WJ9XF9czVT> (`#development`, `#diy-boards`) | Bruce ile ilgili sorular, ortak test, StickS3 bakımı |
| **bmorcelli** (Launcher + LauncherHub sahibi) — GitHub: [@bmorcelli](https://github.com/bmorcelli) | Launcher kataloğu, `giveMeTheList` kayıtları, CDN yükleme |
| **M5Stack** — <https://m5burner.m5stack.com/> destek | M5Burner hesabı, CDN erişimi, kayıt onayı |
| **Bruce GitHub Discussions** — <https://github.com/BruceDevices/firmware/discussions> | Sürüm duyuruları, topluluk geri bildirimi |

Katalog kaydı için en doğrudan yol **bmorcelli'ye Discord üzerinden yazmak**. Kısa bir mesaj yeterli:

> Selam, M5StickS3 için kaynak koddan derlenen bir Bruce dağıtımı yaptım: `MrSpy00/BruceEvolution` (AGPL-3.0, upstream atfı `NOTICE.md` içinde). v0.2 birleşik `.bin` release'te hazır ve `merged` formatında. Launcher kataloğuna `sticks3` kategorisinde eklemek istiyorum; `giveMeTheList` kaydı için ne yapmam gerekiyor?

---

## 4. Cover görseli hazırlama

Katalog, `cover` alanında 320×320 (bazı kayıtlarda 512×512) PNG bekler.

- **Boyut:** 320×320 px, PNG, < 200 KB.
- **İçerik:** cihaz ekranından bir kare + proje adı. Ekran görüntüsü için cihazda `Config > Display & UI` altından temayı ayarlayıp ana menüyü fotoğrafla; ya da `Aseprite` ile 320×320 bir kapak çiz.
- **Yükleme:** Kayıt formundaki `cover` alanına doğrudan yükle; harici URL kullanma.

Aseprite ile hazırlıyorsan: 320×320 canvas, `File > Export > Export As > PNG`, indexed palet kullanma (24-bit RGB), arka planı opak tut.

---

## 5. Yayın sonrası kontrol listesi

- [ ] `curl https://api.launcherhub.net/giveMeTheList` çıktısında `BruceEvolution` görünüyor.
- [ ] `category` = `sticks3`, `esp` = `s3`.
- [ ] `versions[0].install.format` = `merged`.
- [ ] `file` URL'i indirilebilir ve SHA-256'sı `SHA256SUMS.txt` ile eşleşiyor.
- [ ] Launcher uygulamasında `sticks3` kategorisinde aramada çıkıyor ve kurulum tamamlanıyor.
- [ ] Kurulum sonrası cihaz `BruceEvo-0.2` sürümüyle açılıyor.

---

## 6. Sürüm güncellemesi

Dosya adları **sürüm içermez** (`BruceEvolution-m5stack-sticks3.bin`), bu yüzden katalogdaki `file` alanını hiç değiştirmen gerekmez — yeni bir GitHub release yayınlamak yeterli:

```
https://github.com/MrSpy00/BruceEvolution/releases/latest/download/BruceEvolution-m5stack-sticks3.bin
```

Yalnızca `version` alanını güncelle:

```json
{
  "version": "0.2",
  "published_at": "2026-12-04",
  "file": "https://github.com/MrSpy00/BruceEvolution/releases/latest/download/BruceEvolution-m5stack-sticks3.bin",
  "install": { "format": "merged" }
}
```

Launcher, `versions` dizisinin son elemanını "en güncel" olarak gösterir. Sıralamayı bozarsan eski sürüm öne çıkar.
