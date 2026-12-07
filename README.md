# Emir OS v0.2

![Emir OS — theme preview](docs/images/theme-preview.svg)

> Tasarım önizlemesi: SVG mockup; fiziksel cihaz ekran görüntüsü değildir. Örnek saat ve pil değerleri gösterilmektedir.

M5StickC Plus2 için bağımsız, dikey 135x240 ekranlı başlangıç firmware'i. C++ / Arduino / M5Unified / PlatformIO. NEMO'yu değiştiren bir prototiptir, derlenmiş veya fiziksel cihazda test edilmiş firmware değildir.

## Kurulum (Windows / macOS)
1. VS Code ve PlatformIO IDE eklentisini yükleyin.
2. `git clone https://github.com/j4ckcaver/emir-os.git` ile projeyi indirin ve `platformio.ini` bulunan `emir-os` klasörünü VS Code ile açın.
3. M5StickC Plus2'yi veri aktarımı destekleyen USB kablosuyla bağlayın.
4. PlatformIO Build (tik) çalıştırın. Terminal alternatifi: `pio run`.
5. Başarılı derleme sonrası Upload (sağ ok) veya `pio run -t upload`.
6. Port görünmezse resmi M5Stack CH9102 sürücüsünü kontrol edin: https://docs.m5stack.com/en/core/StickC-Plus2

İlk derleme internet gerektirir. Upload mevcut NEMO firmware'ini değiştirir. Geri dönmek için NEMO'yu tekrar yükleyebilirsiniz; mevcut ayarların korunması garanti değildir. Önce gerekiyorsa flash yedeği alın. Cihazın M5StickC Plus2 olduğundan emin olun.

## Kontroller
- A (ön M düğmesi): aç / seç / değiştir.
- B (yan düğme): sonraki öğe; ana ekranda ekranı kapatır.
- B'ye 0.8 saniye bas: geri. Ana ekranda ekranı kapatır.
- Ekran kapalıyken A veya B: uyandırır, tuşun ilk basımı yalnızca uyanma içindir.
- Ayarlar: parlaklık (10–100%), otomatik kapanma (15/30/60 sn veya kapalı). NVS'de saklanır.
- Timer ekranında A başlat/durdur; B sıfırla; uzun B geri.
- Games: B ile oyun seç, A ile aç. Oyunlarda B geri, A oyuna özel aksiyon.
- Fiziksel güç düğmesi C, cihazın kendi donanım davranışına bırakılmıştır.

## Games (v0.2)
- **Tilt maze:** her oyun açılışında veya A ile yeniden başlatmada rastgele DFS ile çözülebilir bir labirent üretilir. Top sürekli ivme, sürtünme ve duvar çarpışması ile hareket eder.
  - İlk açılışta 3 adımlı kalibrasyon: ekran yukarı bakacak şekilde düz tut, A; sağ kenarı aşağı eğ, A; alt kenarı aşağı eğ, A. Her adımda konumu sabit tut. Kalibrasyondan sonra tekrar düz tutarak başla.
  - Oyun sırasında A yeni labirent, A'ya uzun basma (0.8 sn) yeniden kalibrasyon, B geri. Kalibrasyon cihaz yeniden başlatılana kadar korunur.
  - Alt satırda X/Y eğim değerleri canlı gösterilir. IMU not found / No IMU data uyarısı sensörün okunamadığı anlamına gelir. Sensör ve yön kalibrasyonu fiziksel cihazda doğrulanmalıdır.
- **Reflex:** A ile başlat, rastgele beklemeden sonra yeşil ekranda A'ya bas. Tepki süresi ve kalıcı en iyi skor (ms). Erken basış hata sayılır.
- **Dice:** A ile animasyonlu altı yüzlü zar at.
- Oyunlar çevrimdışı çalışır. B ile geri dön. Otomatik ekran kapanması korunur; zar animasyonu ve refleks testi ekran kapanırsa iptal olur.

## Saat
Cihaz USB ile bağlıyken ve seri monitor kapalıyken `pio run -t sync-time` çalıştırın. Bilgisayarın güncel yerel tarih ve saati otomatik aktarılır; firmware yeniden yüklenmez. Birden fazla seri cihaz varsa `pio run -t sync-time --upload-port COM3` gibi doğru portu belirtin. Cihazın mevcut `TIME` komutunu desteklemesi gerekir. Manuel alternatif: `pio device monitor` üzerinden `TIME YYYY-MM-DD HH:MM:SS` gönderin. NTP yoktur.

## Kapsam ve sınırlar
- Gerçek batarya seviyesi; Wi-Fi kapalı / offline.
- Wi-Fi provisioning ve BLE, mobil uygulama ve ağ özellikleri henüz yoktur. Wi-Fi satırı yalnızca durum gösterir.
- 10 saniyede ekran kısılır, varsayılan 30 saniyede LCD paneli uykuya alınır ve arka ışık kapatılır. ESP32 işlemcisi çalışmayı sürdürür; gerçek MCU light/deep sleep sonraki aşamada donanım üzerinde test edilerek eklenecektir.
- PlatformIO derlemesi ve cihaz testi bu paketin hazırlandığı ortamda yapılmadı. İlk yüklemede ekran yönü, metinler, tuşlar, pil ölçümü ve LCD uyandırma davranışını kontrol edin.

## Tema

Minimal, dikey 135 × 240 arayüz. Siyah zemin (`#080808`), beyaz metin (`#EEEEEE`), yeşil vurgu (`#B5EF8C`), Hata kırmızısı (`#FF625C`).

| Home | Menu | Settings | Games |
| --- | --- | --- | --- |
| ![Home](docs/images/home.svg) | ![Menu](docs/images/menu.svg) | ![Settings](docs/images/settings.svg) | ![Games](docs/images/games.svg) |
