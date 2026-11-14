// ESP32 Ethernet Devboard - Üretim Test Kodu (modem/DHCP GEREKTİRMEZ)
// Kart doğrudan bilgisayara Ethernet kablosuyla bağlanarak test edilir.
//
// Karta sabit IP verilir: 169.254.100.100 / 255.255.0.0
// Bilgisayarın Ethernet kartı da aynı ağda olmalı:
//   - DHCP bırakılırsa Windows ~30-60 sn sonra kendine 169.254.x.x verir (otomatik), VEYA
//   - Elle: IP 169.254.100.1, maske 255.255.0.0
//
// Testler:
//   1) Kod yükleme / seri port  -> bu çıktıyı görüyorsanız yükleme çalışıyor
//   2) PHY (LAN8720) algılandı  -> "PHY: BASARILI"
//   3) Link UP                  -> kablo + bilgisayar kartı ile fiziksel bağlantı
//   4) Bilgisayardan:  ping 169.254.100.100   ve   http://169.254.100.100  (cevap "ESP32 ETH OK")
//   5) Kart her saniye UDP broadcast (port 4210) yollar

#include <Arduino.h>
#include <ETH.h>
#include <WebServer.h>
#include <WiFiUdp.h>

#define ETH_ADDR 1
#define ETH_POWER_PIN -1
#define ETH_MDC_PIN 23
#define ETH_MDIO_PIN 18
#define ETH_TYPE ETH_PHY_LAN8720
#define ETH_CLK_MODE ETH_CLOCK_GPIO17_OUT

IPAddress testIp(169, 254, 100, 100);
IPAddress testGw(169, 254, 100, 1);
IPAddress testMask(255, 255, 0, 0);

WebServer server(80);
WiFiUDP udp;
bool phyOk = false;
bool linkUp = false;
unsigned long httpHits = 0;

void WiFiEvent(WiFiEvent_t event)
{
  switch (event)
  {
  case ARDUINO_EVENT_ETH_START:
    Serial.println("[EVENT] ETH start");
    ETH.setHostname("esp32-ethernet");
    break;
  case ARDUINO_EVENT_ETH_CONNECTED:
    Serial.println("[EVENT] Link UP");
    linkUp = true;
    break;
  case ARDUINO_EVENT_ETH_GOT_IP:
    Serial.print("[EVENT] IP: ");
    Serial.println(ETH.localIP());
    break;
  case ARDUINO_EVENT_ETH_DISCONNECTED:
    Serial.println("[EVENT] Link DOWN");
    linkUp = false;
    break;
  case ARDUINO_EVENT_ETH_STOP:
    Serial.println("[EVENT] ETH stop");
    linkUp = false;
    break;
  default:
    break;
  }
}

void setup()
{
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== ESP32 Ethernet Devboard Test ===");
  Serial.println("Kod yukleme/seri port: CALISIYOR");

  WiFi.onEvent(WiFiEvent);
  phyOk = ETH.begin(ETH_ADDR, ETH_POWER_PIN, ETH_MDC_PIN, ETH_MDIO_PIN, ETH_TYPE, ETH_CLK_MODE);
  Serial.printf("PHY (LAN8720): %s\n", phyOk ? "BASARILI" : "BASARISIZ");
  if (!phyOk)
    Serial.println("-> Ethernet cipi algilanamadi (cip/lehim/guc sorunu).");

  server.on("/", []()
            {
    httpHits++;
    server.send(200, "text/plain", "ESP32 ETH OK"); });
  server.begin();
  udp.begin(4210);
}

void loop()
{
  server.handleClient();

  static unsigned long lastPrint = 0;
  if (millis() - lastPrint < 1000)
    return;
  lastPrint = millis();

  if (!phyOk)
  {
    Serial.println("PHY BASARISIZ");
    return;
  }

  if (!ETH.linkUp())
  {
    Serial.println("Link: DOWN (kablo takili mi? bilgisayar Ethernet karti acik mi?)");
    return;
  }

  // Sabit IP: START olayında ayarlanamıyor (DHCP istemcisi çalışıyor), link UP olunca ayarla
  if (ETH.localIP() != testIp)
  {
    bool ok = ETH.config(testIp, testGw, testMask);
    Serial.printf("Sabit IP ayarlaniyor: %s\n", ok ? "OK" : "basarisiz, tekrar denenecek");
    return;
  }

  Serial.printf("Link: UP %d Mbps %s | IP=%s | MAC=%s | HTTP istek=%lu\n",
                ETH.linkSpeed(), ETH.fullDuplex() ? "full" : "half",
                ETH.localIP().toString().c_str(), ETH.macAddress().c_str(), httpHits);

  // Bilgisayar tarafında görülebilsin diye UDP broadcast
  udp.beginPacket(IPAddress(255, 255, 255, 255), 4210);
  udp.printf("ESP32 ETH TEST uptime=%lus", millis() / 1000);
  udp.endPacket();
}