#include <WiFi.h>
#include <HTTPClient.h>
#include <HardwareSerial.h>
#include <TinyGPS++.h>
#include <WiFiClientSecure.h>

// ==================== 1. CAU HINH WIFI & TELEGRAM BOT ====================
const char* ssid     = "";     // Tên Wi-Fi / Hotspot 4G
const char* password = "";        // Mật khẩu Wi-Fi

// Cấu hình Telegram Bot
String botToken = ""; 
String chatId   = "";                                  

// ==================== 2. CAU HINH CHAN LINH KIEN ====================
#define BUTTON_SOS_PIN 4   // Module Button OUT -> GPIO 4
#define TRIG_PIN       5   // HC-SR04 Trig -> GPIO 5
#define ECHO_PIN       18  // HC-SR04 Echo -> GPIO 18
#define BUZZER_PIN     19  // Buzzer -> GPIO 19

#define RXD2 16            // GPS TX -> GPIO 16 (RX2)
#define TXD2 17            // GPS RX -> GPIO 17 (TX2)

TinyGPSPlus gps;
HardwareSerial gpsSerial(2);

// Quản lý chống bấm dồn nút SOS (chờ 3s giữa các lần bấm)
unsigned long lastSosTime = 0;
const unsigned long sosDebounce = 3000; 

unsigned long lastUltrasonicTime = 0; // Quản lý chu kỳ đo siêu âm

// ==================== HAM DO KHOANG CACH HC-SR04 ====================
float getDistanceCM() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 8000); // Timeout 8ms (~1.3m) tránh làm trễ GPS
  
  if (duration == 0) return 999.0;
  return (duration * 0.0343) / 2.0;
}

// ==================== HAM GUI TIN NHAN TELEGRAM (FIX LOI) ====================
void sendTelegramSOS(float lat, float lng) {
  // 1. Kiểm tra & tự động kết nối lại Wi-Fi nếu bị rớt ngầm
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("⚠️ Wi-Fi bi mat ket noi! Dang ket noi lai...");
    WiFi.disconnect();
    WiFi.reconnect();
    
    unsigned long startReconn = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startReconn < 5000) {
      delay(200);
      Serial.print(".");
    }
    Serial.println();
  }

  // 2. Thực hiện gửi Telegram
  if (WiFi.status() == WL_CONNECTED) {
    // Còi bíp 3 tiếng ngắn báo hiệu bắt đầu phát tín hiệu SOS
    for (int i = 0; i < 3; i++) {
      digitalWrite(BUZZER_PIN, HIGH); delay(100);
      digitalWrite(BUZZER_PIN, LOW);  delay(100);
    }

    WiFiClientSecure client;
    client.setInsecure();   // Bỏ qua chứng chỉ SSL
    client.setTimeout(15);  // Timeout 15s tránh đứt kết nối ngầm

    HTTPClient http;

    String mapUrl = "https://maps.google.com/?q=" + String(lat, 6) + "," + String(lng, 6);
    String message = "🚨 CANH BAO KHAN CAP SOS!\nNguoi than can tro giup tai vi tri:\n" + mapUrl;

    String url = "https://api.telegram.org/bot" + botToken + "/sendMessage";

    if (http.begin(client, url)) {
      http.addHeader("Content-Type", "application/json");

      // Gửi theo định dạng JSON Payload (Không lo lỗi ký tự / xuống dòng)
      String jsonPayload = "{\"chat_id\":\"" + chatId + "\",\"text\":\"" + message + "\"}";

      Serial.println("\n[KICH HOAT SOS] Dang gui tin nhan vi tri thuc len Telegram...");
      int httpCode = http.POST(jsonPayload);

      if (httpCode > 0) {
        Serial.print("-> [Telegram] Ma phan hoi HTTP: ");
        Serial.println(httpCode);
        if (httpCode == 200) {
          Serial.println("-> [Telegram] HOAN THANH: Tin nhan da gui thanh cong!");
        } else {
          Serial.println("-> [Telegram] Phản hồi lỗi: " + http.getString());
        }
      } else {
        Serial.print("-> [Telegram] Loi ket noi mang (httpCode): ");
        Serial.println(httpCode);
      }

      http.end(); // Giải phóng RAM
    } else {
      Serial.println("-> [Telegram] Khong the khoi tao SSL!");
    }
  } else {
    Serial.println("❌ [Loi] Khong co Wi-Fi de gui Telegram!");
  }
}

// ==================== SETUP ====================
void setup() {
  Serial.begin(115200);

  // Khởi tạo Serial2 đọc GPS
  gpsSerial.begin(9600, SERIAL_8N1, RXD2, TXD2);

  // Cấu hình chân IO
  pinMode(BUTTON_SOS_PIN, INPUT_PULLDOWN); // Dùng PULLDOWN chống nhiễu nút
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  // Kết nối Wi-Fi
  WiFi.begin(ssid, password);
  Serial.print("Dang ket noi Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n-> Wi-Fi Da Ket Noi Thanh Cong!");
  Serial.print("IP ESP32: ");
  Serial.println(WiFi.localIP());

  // Bíp 1 tiếng dài báo hiệu sẵn sàng
  digitalWrite(BUZZER_PIN, HIGH); delay(200); digitalWrite(BUZZER_PIN, LOW);
}

// ==================== LOOP ====================
void loop() {
  // 1. Luôn cập nhật dữ liệu GPS từ UART
  while (gpsSerial.available() > 0) {
    gps.encode(gpsSerial.read());
  }

  // 2. NÚT BẤM SOS
  if (digitalRead(BUTTON_SOS_PIN) == HIGH) {
    if (millis() - lastSosTime > sosDebounce) {
      Serial.println("\n[KICH HOAT SOS] Dang co tim tin hieu GPS thuc te...");
      
      unsigned long startWait = millis();
      bool foundGps = false;

      while (millis() - startWait < 5000) {
        while (gpsSerial.available() > 0) {
          gps.encode(gpsSerial.read());
        }
        // Nếu bắt được vị trí hợp lệ và dữ liệu mới dưới 2 giây
        if (gps.location.isValid() && gps.location.age() < 2000) {
          foundGps = true;
          break; // Thoát vòng lặp chờ ngay khi có tọa độ chuẩn
        }
        delay(10);
      }

      // Xử lý sau khi chờ
      if (foundGps) {
        float lat = gps.location.lat();
        float lng = gps.location.lng();
        sendTelegramSOS(lat, lng);
      } else {
        Serial.println("KHONG LAY DUOC TOA DO GPS THUC TE!.");
        
        // Còi cảnh báo 2 tiếng DÀI báo cho người dùng biết không có sóng GPS
        digitalWrite(BUZZER_PIN, HIGH); delay(600);
        digitalWrite(BUZZER_PIN, LOW);  delay(200);
        digitalWrite(BUZZER_PIN, HIGH); delay(600);
        digitalWrite(BUZZER_PIN, LOW);
      }

      lastSosTime = millis();
    }
  }

  // 3. CANH BAO VAT CAO HC-SR04 (Đo theo chu kỳ 60ms để không nghẽn loop)
  if (millis() - lastUltrasonicTime > 60) {
    float distance = getDistanceCM();
    if (distance > 0.0 && distance <= 150.0) {
      digitalWrite(BUZZER_PIN, HIGH);
    } else {
      digitalWrite(BUZZER_PIN, LOW);
    }
    lastUltrasonicTime = millis();
  }

  // 4. Debug GPS Serial Monitor
  static unsigned long lastDebug = 0;
  if (millis() - lastDebug > 2000) {
    Serial.print("[GPS] Ve tinh: ");
    Serial.print(gps.satellites.value());
    if (gps.location.isValid()) {
      Serial.print(" | Lat: "); Serial.print(gps.location.lat(), 6);
      Serial.print(" | Lng: "); Serial.println(gps.location.lng(), 6);
    } else {
      Serial.println(" | Chua co tin hieu ve tinh...");
    }
    lastDebug = millis();
  }
}