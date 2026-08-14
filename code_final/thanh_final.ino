#include <WiFi.h>
#include "ThingSpeak.h"

// ---------- Cau hinh WiFi ---------
const char* ssid    = "BKSTAR TANG 4";
const char* password = "bkstar2021";

// ---------- Cau hinh ThingSpeak ---------
unsigned long channelID     = 3445553;          
const char*   writeAPIKey   = "L306P08DCVIXMRIG"; 
WiFiClient client;

// ---------- Cau hinh cam bien ---------
#define RAIN_PIN 34
#define SOIL_PIN 35

unsigned long thoiGianGuiTruoc = 0;
const unsigned long CHU_KY_GUI = 20000; // 20 giay/lan (>= 15s theo quy dinh ThingSpeak)

void ketNoiWiFi() {
  Serial.print("Dang ket noi WiFi");
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nDa ket noi WiFi. IP: " + WiFi.localIP().toString());
}

void setup() {
  Serial.begin(115200);
  pinMode(RAIN_PIN, INPUT);
  pinMode(SOIL_PIN, INPUT);
  ketNoiWiFi();
  ThingSpeak.begin(client);
}

void loop() {
  // Tu ket noi lai neu mat WiFi
  if (WiFi.status() != WL_CONNECTED) {
    ketNoiWiFi();
  }

  if (millis() - thoiGianGuiTruoc >= CHU_KY_GUI) {
    // 1. Doc cam bien mua va dat (Analog 0-4095 -> quy doi % )
    int giaTriMuaRaw = analogRead(RAIN_PIN);
    int giaTriDatRaw = analogRead(SOIL_PIN);

    float phanTramMua = map(giaTriMuaRaw, 4095, 0, 0, 100);
    float phanTramDat = map(giaTriDatRaw, 4095, 0, 0, 100);

    // 2. Gan gia tri vao tung Field
    ThingSpeak.setField(4, phanTramMua);
    ThingSpeak.setField(3, phanTramDat);

    // 3. Gui du lieu len ThingSpeak
    int ketQua = ThingSpeak.writeFields(channelID, writeAPIKey);
    if (ketQua == 200) {
      Serial.println("Gui du lieu THANH CONG len ThingSpeak!");
    } else {
      Serial.println("Loi khi gui du lieu. Ma loi HTTP: " + String(ketQua));
    }

    // In ra Serial de kiem tra
    Serial.println("---- Du lieu vua gui ----");
    Serial.println("Luong mua: " + String(phanTramMua) + " %");
    Serial.println("Do am dat: " + String(phanTramDat) + " %");
    Serial.println("--------------------------");

    thoiGianGuiTruoc = millis();
  }
}
