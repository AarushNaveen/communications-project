#include <SPI.h>
#include <LoRa.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "DHT.h"

// --- LoRa SX1278 Pin Definitions ---
#define LORA_SS    5
#define LORA_RST   14
#define LORA_DIO0  2

// --- OLED Definitions ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// --- DHT Sensor ---
#define DHTPIN 32      // DHT sensor connected to GPIO 35
#define DHTTYPE DHT11  // Change to DHT22 if you're using that sensor
DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(9600);

  // --- Initialize OLED ---
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 failed"));
    while (true);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("LoRa TX Starting...");
  display.display();

  // --- Reset and Init LoRa ---
  pinMode(LORA_RST, OUTPUT);
  digitalWrite(LORA_RST, LOW);
  delay(100);
  digitalWrite(LORA_RST, HIGH);
  delay(100);

  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);
  if (!LoRa.begin(433E6)) {
    Serial.println("LoRa init failed!");
    display.setCursor(0, 20);
    display.println("LoRa Failed!");
    display.display();
    while (true);
  }

  // --- Initialize DHT ---
  dht.begin();

  Serial.println("LoRa TX Ready");
  display.setCursor(0, 20);
  display.println("LoRa Ready");
  display.display();
  delay(1000);
}

void loop() {
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  // --- Check for sensor errors ---
  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("DHT reading failed!");
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("DHT Error!");
    display.display();
    delay(2000);
    return;
  }

  // --- Create message for transmission ---
  String message = "Temp:" + String(temperature, 1) + "C  Hum:" + String(humidity, 1) + "%";

  // --- Send over LoRa ---
  LoRa.beginPacket();
  LoRa.print(message);
  LoRa.endPacket();

  // --- Serial Output ---
  Serial.print("Sent -> ");
  Serial.println(message);

  // --- Display on OLED ---
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("LoRa TX");
  display.setCursor(0, 20);
  display.print("Temp: ");
  display.print(temperature, 1);
  display.println(" C");
  display.setCursor(0, 35);
  display.print("Hum:  ");
  display.print(humidity, 1);
  display.println(" %");
  display.display();

  delay(5000);  // Send every 5 seconds
}
