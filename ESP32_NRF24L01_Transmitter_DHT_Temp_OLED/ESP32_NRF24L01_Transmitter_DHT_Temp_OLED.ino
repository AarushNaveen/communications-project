// ===== ESP32 + nRF24L01 TRANSMITTER =====
// Hardware: CE=GPIO4, CSN=GPIO5, SCK=18, MISO=19, MOSI=23
// OLED: SDA=21, SCL=22, addr 0x3C
// DHT11 on GPIO14 (change if needed)

#include <Arduino.h>
#include <SPI.h>
#include <RF24.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

// ---------- Pins ----------
#define CE_PIN   4
#define CSN_PIN  5
#define DHT_PIN  14
#define DHT_TYPE DHT11

// ---------- Radio ----------
RF24 radio(CE_PIN, CSN_PIN);
const byte address[6] = "P1P1";  // 5-byte pipe name (must match RX)
struct Payload {
  float t;       // temperature (°C)
  float h;       // humidity (%)
  uint32_t cnt;  // packet counter
};

// ---------- OLED ----------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ---------- Sensors ----------
DHT dht(DHT_PIN, DHT_TYPE);

// ---------- State ----------
uint32_t txCount = 0;
unsigned long lastSendMs = 0;
const unsigned long sendIntervalMs = 1000;

void oledInit() {
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    // If OLED init fails, keep going headless
  } else {
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println("TX: ESP32 + nRF24");
    display.println("Init OLED OK");
    display.display();
  }
}

void oledShow(float t, float h, bool sentOK) {
  display.clearDisplay();
  display.setCursor(0, 0);
  display.setTextSize(1);
  display.println("TX: DHT11 -> nRF24");
  display.print("CH:"); display.print(90);
  display.print("  DR:"); display.println("250kbps");
  display.print("Pkt: "); display.println(txCount);

  display.setTextSize(2);
  display.setCursor(0, 24);
  display.print(t, 1); display.print((char)247); display.print("C");
  display.setCursor(0, 46);
  display.print(h, 0); display.print("%");

  display.setTextSize(1);
  display.setCursor(90, 54);
  display.print(sentOK ? "SENT" : "FAIL");
  display.display();
}

void radioInit() {
  radio.begin();                 // uses VSPI default pins
  radio.setChannel(90);          // reduce Wi-Fi overlap
  radio.setDataRate(RF24_250KBPS);
  radio.setPALevel(RF24_PA_LOW); // start conservative; raise if needed
  radio.setRetries(3, 5);        // delay, count
  radio.openWritingPipe(address);
  radio.stopListening();
}

void setup() {
  Serial.begin(115200);
  delay(200);
  oledInit();
  dht.begin();
  radioInit();
  Serial.println("Transmitter ready.");
}

void loop() {
  if (millis() - lastSendMs < sendIntervalMs) return;
  lastSendMs = millis();

  float h = dht.readHumidity();
  float t = dht.readTemperature(); // Celsius

  // Handle NaN from DHT
  if (isnan(h) || isnan(t)) {
    Serial.println("DHT read failed.");
    oledShow(NAN, NAN, false);
    return;
  }

  Payload p{t, h, ++txCount};

  bool ok = radio.write(&p, sizeof(p));
  Serial.printf("TX #%lu  T=%.1fC  H=%.0f%%  %s\n",
                (unsigned long)txCount, t, h, ok ? "OK" : "FAIL");

  oledShow(t, h, ok);
}
