# tools/ — cihaz test araçları

Bu araçlar M5StickS3'ü **seri porttan** sürer. Firmware'e eklenen `evo_*` komutlarıyla
birlikte, ekrana dokunmadan davranışı ölçmek için yazıldılar.

## Ön koşullar

- PlatformIO Python: `X:\Uygulamalar\PlatformIO\penv\Scripts\python.exe` (pyserial ile gelir)
- Ya da sistem Python 3 + `pip install pyserial bleak`
- Cihaz `COM10` (değiştirmek için `serial_cli.py` içindeki `PORT`)

> **ESP32-S3 USB-Serial/JTAG:** `RTS` pini `EN`'e, `DTR` pini `GPIO0`'a bağlıdır.
> Port **açılırken** RTS assert edilirse çip reset'te kalır ve port "ölü" görünür.
> `serial_cli.open_port()` bu yüzden pinleri `open()` öncesi ayarlar. Flash'tan sonra
> cihaz ROM download modunda kalırsa `esptool ... --after hard-reset run` ile çıkarın.

## Araçlar

| Dosya | Ne yapar |
| :--- | :--- |
| `serial_cli.py` | Temel köprü. `python tools/serial_cli.py info evo_mem` — portu resetlemeden açar, komut gönderir. `--boot` ile açılış logunu basar. |
| `menu.py` | Menü sürücüsü. `optionsJSON` / `options <n>` / `nav <tuş>` üzerinden menülerde gezinir: `Menu().to_main()`, `.open("BLE")`, `.pick("BLE Spam")`. |
| `menu_sweep.py` | Her üst menüyü açar, kapatır, cihazın canlı kaldığını doğrular. `--deep` ile alt girdilere de girer. |
| `spam_prove.py` | Cihazda BLE spam başlatır, **aynı anda** PC radyosuyla tarar: paketlerin gerçekten havada olduğunu kanıtlar. |
| `ble_adv_dump.py` | Tüm reklam alanlarını (manufacturer data, service data, isim, UUID) döker. Beacon'da manufacturer data yoktur, Android service data kullanır. |
| `ble_watch.py` | Basit RSSI sıralı tarayıcı. |
| `spam_menu_bench.py` | Menüden spam açar ve saniyede kaç benzersiz reklam adresi görüldüğünü sayar. |
| `spam_selfscan.py` | Cihazın kendi taramasıyla kendi yayınını kontrol eder (Windows tek COM portuna izin verdiği için sıralı çalışır). |
| `flash_backup.py` | 8 MB flash'ı parçalı okur. esptool tek seferde çok MB okurken takıldığı için 64 KB parçalar + yeniden deneme kullanır. |

## Firmware tarafındaki karşılıkları

```text
evo_mem                              heap / DMA / PSRAM durumu
evo_nrf [status|cap|nocap|diag]      nRF24 teşhisi
evo_ble_scan <saniye>                BLE tarama, isim + adres tipi + RSSI
evo_ble_death sweep|drop|flood|mass  BLE Death
evo_ble_spam <tür> <indeks> <saniye> BLE spam, ekran olmadan (full build)
display start|stop|dump|info         TFT log kaydı (dump artık heap kullanır)
```

`evo_ble_spam` türleri: `apple_pairing`, `apple_action`, `apple_nyob`, `android`,
`swift`, `samsung`, `beacon`, `random`. Samsung'da indeks `0–3` kullanın; 4. girdi
"Add New Custom Name" olduğu için klavye açar ve başlıksız modda bekler.
