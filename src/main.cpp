#include <Arduino.h>
#include <ETH.h>
#include <WebServer.h>
#include <WiFiUdp.h>

// LAN8720 PHY'nin ESP32 üzerindeki donanim baglanti ayarlari.
#define ETH_ADDR 1
#define ETH_POWER_PIN -1
#define ETH_MDC_PIN 23
#define ETH_MDIO_PIN 18
#define ETH_TYPE ETH_PHY_LAN8720
#define ETH_CLK_MODE ETH_CLOCK_GPIO17_OUT

// Dogrudan bilgisayar baglantisi icin kullanilan sabit ag ayarlari.
IPAddress testIp(169, 254, 100, 100);
IPAddress testGw(169, 254, 100, 1);
IPAddress testMask(255, 255, 0, 0);

// HTTP sunucusu, UDP yayini ve Ethernet test durumunu tutan degiskenler.
WebServer server(80);
WiFiUDP udp;
bool phyOk = false;
bool linkUp = false; 
unsigned long httpHits = 0;

// Ethernet baslama, link ve IP olaylarini seri porta yazar; link durumunu gunceller.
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
  // Seri tanilama ciktilarini baslat.
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== ESP32 Ethernet Devboard Test ===");
  Serial.println("Kod yukleme/seri port: CALISIYOR");

  // Ethernet olaylarini dinle ve LAN8720 PHY'yi baslat.
  WiFi.onEvent(WiFiEvent);
  phyOk = ETH.begin(ETH_ADDR, ETH_POWER_PIN, ETH_MDC_PIN, ETH_MDIO_PIN, ETH_TYPE, ETH_CLK_MODE);
  Serial.printf("PHY (LAN8720): %s\n", phyOk ? "BASARILI" : "BASARISIZ");
  if (!phyOk)
    Serial.println("-> Ethernet cipi algilanamadi (cip/lehim/guc sorunu).");

  // Kok HTTP adresine test yaniti ver ve UDP 4210 portunu kullanima hazirla.
  server.on("/", []()
            {
    httpHits++;
    server.send(200, "text/plain", "ESP32 ETH OK"); });
  server.begin();
  udp.begin(4210);
}

void loop()
{
  // Gelen HTTP isteklerini isle.
  server.handleClient();

  // Seri durum kontrolu ve UDP yayini saniyede bir kez yapilir.
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint < 1000)
    return;
  lastPrint = millis();

  // PHY basarisizsa veya fiziksel Ethernet linki yoksa testi beklet.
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

  // Link geldikten sonra sabit IP'yi uygula; basarisizsa sonraki turda yeniden dene.
  // Sabit IP: START olayında ayarlanamıyor (DHCP istemcisi çalışıyor), link UP olunca ayarla
  if (ETH.localIP() != testIp)
  {
    bool ok = ETH.config(testIp, testGw, testMask);
    Serial.printf("Sabit IP ayarlaniyor: %s\n", ok ? "OK" : "basarisiz, tekrar denenecek");
    return;
  }

  // Baglanti bilgilerini yazdir ve bilgisayara UDP broadcast gonder.
  Serial.printf("Link: UP %d Mbps %s | IP=%s | MAC=%s | HTTP istek=%lu\n",
                ETH.linkSpeed(), ETH.fullDuplex() ? "full" : "half",
                ETH.localIP().toString().c_str(), ETH.macAddress().c_str(), httpHits);

  // Bilgisayar tarafında görülebilsin diye UDP broadcast
  udp.beginPacket(IPAddress(255, 255, 255, 255), 4210);
  udp.printf("ESP32 ETH TEST uptime=%lus", millis() / 1000);
  udp.endPacket();
}