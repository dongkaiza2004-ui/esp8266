#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h> // Dùng WiFiClientSecure cho HTTPS

// ================== Thông tin WiFi ==================
const char* ssid = "PTIT_B5";      // Tên WiFi
const char* password = "";          // Mật khẩu WiFi

// ================== Thông tin Web App Google Sheets ==================
const char* GOOGLE_SHEET_WEB_APP_URL = "https://script.google.com/macros/s/AKfycbwhTF9oBVzyj8QJrQak8oJ33r3Y5sb9E3t3pU96MB9cQt6CT6TCBKiZiFTQa9Oolbc/exec";

// ================== Thông tin Thiết bị ==================
const char* DEVICE_LOCATION = "A101"; 
const long SEND_INTERVAL_MS = 60000; // 60 giây

// ================== Khởi tạo client ==================
WiFiClientSecure client;
HTTPClient http;

// ================== Kết nối WiFi ==================
void setup_wifi() {
    delay(10);
    Serial.println();
    Serial.print("Đang kết nối WiFi: ");
    Serial.println(ssid);

    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }

    Serial.println("\n✅ WiFi đã kết nối!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
}

// ================== Gửi dữ liệu lên Google Sheets ==================
void sendDataToSheet(float temp, float humid, int pm25, int gas) {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("❌ WiFi chưa kết nối. Thử kết nối lại...");
        setup_wifi();
        if (WiFi.status() != WL_CONNECTED) return;
    }

    Serial.print("Đang gửi dữ liệu lên Google Sheets...");

    String jsonPayload = "{";
    jsonPayload += "\"location\":\"" + String(DEVICE_LOCATION) + "\",";
    jsonPayload += "\"temp\":" + String(temp, 1) + ",";
    jsonPayload += "\"humid\":" + String(humid, 1) + ",";
    jsonPayload += "\"pm25\":" + String(pm25) + ",";
    jsonPayload += "\"gas\":" + String(gas);
    jsonPayload += "}";

    // HTTPS request
    client.setInsecure(); // Bỏ qua kiểm tra SSL
    http.begin(client, GOOGLE_SHEET_WEB_APP_URL);
    http.addHeader("Content-Type", "application/json");

    int httpResponseCode = http.POST(jsonPayload);

    if (httpResponseCode > 0) {
        Serial.print("✅ Thành công! HTTP Code: ");
        Serial.println(httpResponseCode);
    } else {
        Serial.print("❌ Lỗi HTTP: ");
        Serial.println(httpResponseCode);
        Serial.println(http.errorToString(httpResponseCode));
    }

    http.end();
}

void setup() {
    Serial.begin(115200);
    setup_wifi();
    client.setInsecure(); // Bỏ qua SSL
}

void loop() {
    static unsigned long lastSendTime = 0;

    if (millis() - lastSendTime >= SEND_INTERVAL_MS) {
        lastSendTime = millis();

        // ================== Giả lập dữ liệu ==================
        float temp  = random(200, 351) / 10.0;  // 20.0 - 35.0 °C
        float humid = random(400, 801) / 10.0;  // 40.0 - 80.0 %
        int pm25    = random(10, 151);          // µg/m³
        int gas     = random(200, 1001);        // PPM khí MQ-2

        // Gửi lên Google Sheets
        sendDataToSheet(temp, humid, pm25, gas);

        // Debug Serial
        Serial.print("📡 Gửi -> Location: ");
        Serial.print(DEVICE_LOCATION);
        Serial.print(", Temp: "); Serial.print(temp);
        Serial.print(" °C, Humid: "); Serial.print(humid);
        Serial.print(" %, PM2.5: "); Serial.print(pm25);
        Serial.print(" µg/m³, Gas: "); Serial.print(gas);
        Serial.println(" PPM");
    }

    // Giữ kết nối WiFi
    if (WiFi.status() != WL_CONNECTED) {
        delay(1);
        setup_wifi();
    }
}
