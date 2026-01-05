#include <Arduino.h>
#include <WiFi.h>
#include <DHT.h>
#include <AntaresESPHTTP.h>
#define ACCESSKEY "6d2037ca7598fc08:53aa9b2181782f19"
#define applicationName "smart-home-sajidan"
#define deviceMonitor "home-monitor"

#define WIFISSID "sajidan"
#define PASSWORD "satuduatigas"

#define DHTPIN 13
#define DHTTYPE DHT11
#define MAGNET 32

AntaresESPHTTP antares(ACCESSKEY);
DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(115200);
  pinMode(MAGNET, INPUT_PULLUP);
  dht.begin();
  antares.setDebug(true);
  antares.wifiConnection(WIFISSID, PASSWORD);
}

void loop() {
  float temperature = dht.readTemperature();
  int magnetState = digitalRead(MAGNET);

  Serial.println(temperature);
  Serial.println(magnetState);

  antares.add("temperature", temperature);
  antares.add("magnet", magnetState);
  antares.send(applicationName, deviceMonitor);

  delay(5000);
}
