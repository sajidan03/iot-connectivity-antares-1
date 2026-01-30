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

  pinMode(MAGNET, INPUT_PULLUP);
  pinMode(RELAY1_PIN, OUTPUT);
  pinMode(RELAY2_PIN, OUTPUT);

  digitalWrite(RELAY1_PIN, HIGH);
  digitalWrite(RELAY2_PIN, HIGH);

  dht.begin();

  antares.setDebug(true);

  WiFi.begin(WIFISSID, PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected");
}

void loop() {
  /* ================== READ SENSOR ================== */
  float temperature = dht.readTemperature();
  float humidity    = dht.readHumidity();

  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("Failed to read from DHT sensor!");
    temperature = 0.0;
    humidity = 0.0;
  }

  int magnetState = digitalRead(MAGNET);

  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.println(" °C");

  Serial.print("Humidity: ");
  Serial.print(humidity);
  Serial.println(" %");

  Serial.print("Magnet: ");
  Serial.println(magnetState);

  /* ================== GET RELAY FROM ANTARES ================== */
  antares.get(applicationName, deviceControl);

  int relay1 = antares.getInt("relay1");
  int relay2 = antares.getInt("relay2");

  if (relay1 != -999999 && relay2 != -999999) {
    lastRelay1 = relay1;
    lastRelay2 = relay2;

    digitalWrite(RELAY1_PIN, relay1 ? LOW : HIGH);
    digitalWrite(RELAY2_PIN, relay2 ? LOW : HIGH);
  }

  /* ================== SEND DATA TO ANTARES ================== */
  antares.add("temperature", temperature);
  antares.add("humidity", humidity);        // 🔥 TAMBAHAN
  antares.add("magnet", magnetState);
  antares.add("relay1", lastRelay1);
  antares.add("relay2", lastRelay2);

  antares.send(applicationName, deviceMonitor);

  Serial.println("Data sent to Antares");
  Serial.println("----------------------------");

  delay(1000);
}