#include <Arduino.h>
#include <WiFi.h>
#include <DHT.h>
#include <AntaresESPHTTP.h>

#define ACCESSKEY "6d2037ca7598fc08:53aa9b2181782f19"
#define applicationName "smart-home-sajidan"
#define deviceMonitor "home-monitor"
#define deviceControl "home-control"

#define WIFISSID "sajidan"
#define PASSWORD "satuduatigas"

#define DHTPIN 14
#define DHTTYPE DHT11
#define MAGNET 32

#define RELAY1_PIN 25
#define RELAY2_PIN 26

AntaresESPHTTP antares(ACCESSKEY);
DHT dht(DHTPIN, DHTTYPE);

int lastRelay1 = 0;
int lastRelay2 = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n=== IoT Device Starting ===");

  pinMode(MAGNET, INPUT_PULLUP);
  pinMode(RELAY1_PIN, OUTPUT);
  pinMode(RELAY2_PIN, OUTPUT);

  digitalWrite(RELAY1_PIN, HIGH);
  digitalWrite(RELAY2_PIN, HIGH);
  Serial.println("Relays initialized to OFF (HIGH)");

  dht.begin();
  Serial.println("DHT sensor initialized");

  antares.setDebug(true);
  
  Serial.print("Connecting to WiFi: ");
  Serial.println(WIFISSID);
  
  WiFi.begin(WIFISSID, PASSWORD);
  int wifiTimeout = 0;
  
  while (WiFi.status() != WL_CONNECTED && wifiTimeout < 20) {
    delay(500);
    Serial.print(".");
    wifiTimeout++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nWiFi connection failed!");
  }
}

void loop() {
  Serial.println("\n=== New Loop Cycle ===");

  /* ================== READ SENSOR ================== */
  float temperature = dht.readTemperature();
  
  // Cek jika pembacaan DHT valid
  if (isnan(temperature)) {
    Serial.println("Failed to read from DHT sensor!");
    temperature = 0.0;
  }
  
  int magnetState = digitalRead(MAGNET);
  
  Serial.println("Sensors read:");
  Serial.print("  Temperature: ");
  Serial.print(temperature);
  Serial.println("°C");
  Serial.print("  Magnet: ");
  Serial.println(magnetState ? "HIGH (Tidak menempel)" : "LOW (Menempel)");

  /* ================== GET RELAY COMMAND FROM ANTARES ================== */
  Serial.println("\nGetting relay command from Antares...");
  Serial.print("  Device: ");
  Serial.println(deviceControl);
  
  // Panggil get() tanpa assignment karena return void
  antares.get(applicationName, deviceControl);
  
  int relay1 = antares.getInt("relay1");
  int relay2 = antares.getInt("relay2");
  
  // Cek jika data valid
  if (relay1 == -999999 || relay2 == -999999) {
    Serial.println("  ERROR: Failed to parse relay data from Antares!");
  } else {
    Serial.println("  Relay commands received:");
    Serial.print("    Relay1: ");
    Serial.println(relay1);
    Serial.print("    Relay2: ");
    Serial.println(relay2);
    
    // Cek jika ada perubahan status relay
    if (relay1 != lastRelay1 || relay2 != lastRelay2) {
      Serial.println("  Relay status changed!");
    }
    
    lastRelay1 = relay1;
    lastRelay2 = relay2;
    
    /* ================== CONTROL RELAY (ACTIVE LOW) ================== */
    digitalWrite(RELAY1_PIN, relay1 ? LOW : HIGH);
    digitalWrite(RELAY2_PIN, relay2 ? LOW : HIGH);
    
    Serial.println("  Relay states applied:");
    Serial.print("    Relay1 Pin ");
    Serial.print(RELAY1_PIN);
    Serial.print(": ");
    Serial.println(relay1 ? "LOW (ON)" : "HIGH (OFF)");
    Serial.print("    Relay2 Pin ");
    Serial.print(RELAY2_PIN);
    Serial.print(": ");
    Serial.println(relay2 ? "LOW (ON)" : "HIGH (OFF)");
  }

  /* ================== SEND DATA TO ANTARES ================== */
  Serial.println("\nSending data to Antares...");
  Serial.print("  Device: ");
  Serial.println(deviceMonitor);
  
  // Reset data sebelumnya
  antares.add("temperature", temperature);
  antares.add("magnet", magnetState);
  antares.add("relay1", lastRelay1);
  antares.add("relay2", lastRelay2);
  
  antares.send(applicationName, deviceMonitor);
  
  Serial.println("  Data sent!");

  /* ================== DISPLAY STATUS ================== */
  Serial.println("\n=== Current Status ===");
  Serial.println("  Sensors:");
  Serial.print("    Temperature: ");
  Serial.print(temperature);
  Serial.println("°C");
  Serial.print("    Magnet: ");
  Serial.println(magnetState);
  Serial.println("  Relays:");
  Serial.print("    Relay1: ");
  Serial.println(lastRelay1 ? "ON" : "OFF");
  Serial.print("    Relay2: ");
  Serial.println(lastRelay2 ? "ON" : "OFF");
  Serial.println("  WiFi:");
  Serial.print("    Status: ");
  Serial.println(WiFi.status() == WL_CONNECTED ? "Connected" : "Disconnected");
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("    Signal: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
  }

  /* ================== DELAY ================== */
  Serial.println("\nWaiting 5 seconds...");
  Serial.println("==================================");
  delay(2000);
}