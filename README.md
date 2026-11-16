# ESP32 Ethernet Devboard Testi

ESP32 tabanlı Ethernet geliştirme kartının temel üretim ve bağlantı testleri için PlatformIO/Arduino yazılımı. Kartı bir bilgisayara doğrudan Ethernet kablosuyla bağlayarak çalışır; modem veya DHCP sunucusu gerekmez.

## Özellikler

- LAN8720 Ethernet PHY'sini başlatır ve algılanıp algılanmadığını seri porta yazar.
- Ethernet bağlantı durumunu, hızı, duplex modunu, IP ve MAC adresini izler.
- Kartın IP adresini `169.254.100.100/16` olarak ayarlar.
- `http://169.254.100.100/` adresinde `ESP32 ETH OK` yanıtını veren HTTP sunucusu açar.
- Bağlantı aktifken her saniye UDP broadcast gönderir (`255.255.255.255:4210`).
- Seri porttan HTTP istek sayısını ve test durumunu raporlar.

## Donanım ve pinler

PlatformIO yapılandırması `esp32doit-devkit-v1` kartını kullanır. Ethernet PHY ayarları:

| Sinyal / ayar | Değer |
| --- | --- |
| PHY | LAN8720 |
| PHY adresi | `1` |
| MDC | GPIO 23 |
| MDIO | GPIO 18 |
| PHY saat modu | GPIO 17 çıkışı |
| PHY güç pini | Kullanılmıyor (`-1`) |

## Gereksinimler

- PlatformIO Core veya VS Code için PlatformIO IDE eklentisi
- ESP32 geliştirme kartı ve LAN8720 Ethernet donanımı
- Bilgisayara bağlamak için Ethernet kablosu

## Derleme ve karta yükleme

Proje kök dizininde PlatformIO CLI ile:

```sh
pio run
pio run -t upload
pio device monitor
```

Seri port hızı `115200` baud'dur. VS Code'da PlatformIO'nun **Build**, **Upload** ve **Monitor** görevleri de kullanılabilir.

## Bağlantı ve test

1. Firmware'i karta yükleyin ve kartı bilgisayara Ethernet kablosuyla bağlayın.
2. Bilgisayarın Ethernet arayüzü aynı `169.254.0.0/16` ağında olmalıdır:
   - DHCP etkin bırakılırsa Windows genellikle 30–60 saniye içinde otomatik `169.254.x.x` adresi atar.
   - Gerekirse bilgisayara elle `169.254.100.1`, alt ağ maskesi `255.255.0.0` verin. Ağ geçidi ve DNS gerekmez.
3. Seri monitörü `115200` baud ile açın. Başlangıçta `PHY (LAN8720): BASARILI`, ardından kablo bağlantısı algılandığında `Link: UP` görülmelidir.
4. Bilgisayardan kartı test edin:

   ```sh
   ping 169.254.100.100
   ```

   Tarayıcıda `http://169.254.100.100/` adresini açın. Beklenen yanıt:

   ```text
   ESP32 ETH OK
   ```

   Başarılı HTTP istekleri seri çıktısındaki `HTTP istek` sayacını artırır.
5. Link aktif ve sabit IP ayarlanmışken kart, UDP `4210` portuna her saniye şu biçimde yayın yapar:

   ```text
   ESP32 ETH TEST uptime=<saniye>s
   ```

## Seri port tanılama

- `PHY (LAN8720): BASARISIZ`: PHY başlatılamadı; Ethernet çipini, beslemeyi ve bağlantıları kontrol edin.
- `Link: DOWN`: Kabloyu ve bilgisayarın Ethernet arayüzünün etkin olduğunu kontrol edin.
- `Sabit IP ayarlaniyor: basarisiz, tekrar denenecek`: IP ayarı başarısız oldu; firmware sonraki döngülerde yeniden dener.
- `Link: UP ...`: Fiziksel bağlantı etkin. Çıktıda bağlantı hızı, duplex modu, IP, MAC ve HTTP istek sayısı yer alır.

## Proje yapısı

```text
├── platformio.ini   # PlatformIO kart, framework ve seri port ayarları
└── src/
    └── main.cpp    # Ethernet başlatma ve test uygulaması
```
