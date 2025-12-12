#include <WiFi.h>
#include <HTTPClient.h>
#include "DHT.h"

// pin detailss
const int D_IN_PIN = 13;   // digital IR output
#define DHTPIN 4
#define DHTTYPE DHT11   // DHT11 or DHT22

DHT dht(DHTPIN, DHTTYPE);

// our wifi surver
const char* ssid = "Entity909";
const char* password = "xbvr1175889";
String server = "http://10.84.226.193:5000/data";

// 
const unsigned long DEBOUNCE_MS = 50;
bool objectDetected = false;

// serial ka time
const unsigned long PRINT_INTERVAL_MS = 500;
unsigned long lastPrint = 0;

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("ESP32 IR + DHT sensors");

  pinMode(D_IN_PIN, INPUT);
  dht.begin();

  // wifiiii connection
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected!");
  Serial.print("ESP32 IP: "); Serial.println(WiFi.localIP());
}

void loop() {
  unsigned long now = millis();

  // ir code
  static int lastRawDigital = HIGH;
  static unsigned long lastChangeTime = 0;

  int rawDigital = digitalRead(D_IN_PIN);

  if (rawDigital != lastRawDigital) {
    lastChangeTime = now;
    lastRawDigital = rawDigital;
  }

  if (now - lastChangeTime >= DEBOUNCE_MS) {
    // LOW = object detected
    objectDetected = (rawDigital == LOW);
  }

  // dht code
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) || isnan(t)) {
    Serial.println("DHT read failed");
    delay(2000);
    return;
  }

  // esp to ras pi
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    String url = server 
      + "?t=" + String(t,2) 
      + "&h=" + String(h,2) 
      + "&ir_digital=" + (objectDetected ? "1":"0");
    http.begin(url);
    int code = http.GET();
    http.end();
    Serial.println("Sent -> " + url);
  } else {
    Serial.println("WiFi disconnected");
  }

  // this is serial monitorr
  if (now - lastPrint >= PRINT_INTERVAL_MS) {
    lastPrint = now;
    Serial.printf("[%7lu ms] digital_raw=%d  object=%s  DHT_T=%.1f  DHT_H=%.1f\n",
                  now, rawDigital, objectDetected ? "YES":"NO", t, h);
  }

  delay(3000); // adjust delay as needed
}