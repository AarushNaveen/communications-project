// ===== ESP32 + nRF24L01 RECEIVER =====
// Hardware: CE=GPIO4, CSN=GPIO5, SCK=18, MISO=19, MOSI=23
// OLED: SDA=21, SCL=22, addr 0x3C

#include <Arduino.h>
#include <SPI.h>
#include <RF24.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---------- Pins ----------
#define CE_PIN   4
#define CSN_PIN  5

// ---------- Radio ----------
RF24 radio(CE_PIN, CSN_PIN);
const byte address[6] = "P1P1"; // MUST match TX
struct Payload {
  float t;
  float h;
  uint32_t cnt;
};

// ---------- OLED ----------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ---------- State ----------
Payload lastRx{};
unsigned long lastRxMs = 0;
const unsigned long staleTimeoutMs = 5000;

void oledInit() {
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    // headless if init fails
  } else {
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println("RX: ESP32 + nRF24");
    display.println("Waiting for data...");
    display.display();
  }
}

void oledShowData(const Payload& p, bool fresh) {
  display.clearDisplay();
  display.setCursor(0, 0);
  display.setTextSize(1);
  display.println("RX: nRF24 -> OLED");
  display.print("CH:"); display.print(90);
  display.print("  DR:"); display.println("250kbps");
  display.print("Pkt: "); display.println(p.cnt);

  display.setTextSize(2);
  display.setCursor(0, 24);
  display.print(p.t, 1); display.print((char)247); display.print("C");
  display.setCursor(0, 46);
  display.print(p.h, 0); display.print("%");

  display.setTextSize(1);
  display.setCursor(86, 0);
  display.print(fresh ? "LIVE" : "STALE");
  display.display();
}

void oledShowWaiting() {
  display.clearDisplay();
  display.setCursor(0, 0);
  display.setTextSize(2);
  display.println("Waiting");
  display.setTextSize(2);
  display.println("for TX...");
  display.setTextSize(1);
  display.setCursor(0, 54);
  display.println("Check power/wiring/channel");
  display.display();
}

void radioInit() {
  radio.begin();
  radio.setChannel(90);
  radio.setDataRate(RF24_250KBPS);
  radio.setPALevel(RF24_PA_LOW);
  radio.openReadingPipe(1, address);
  radio.startListening();
}

void setup() {
  Serial.begin(115200);
  delay(200);
  oledInit();
  radioInit();
  Serial.println("Receiver ready.");
}

void loop() {
  bool got = false;
  Payload rx{};

  if (radio.available()) {
    while (radio.available()) { // read latest in buffer
      radio.read(&rx, sizeof(rx));
    }
    lastRx = rx;
    lastRxMs = millis();
    got = true;
    Serial.printf("RX  Pkt#%lu  T=%.1fC  H=%.0f%%\n",
                  (unsigned long)rx.cnt, rx.t, rx.h);
  }

  if (lastRxMs == 0) {
    oledShowWaiting();
  } else {
    bool fresh = (millis() - lastRxMs) < staleTimeoutMs;
    oledShowData(lastRx, fresh);
  }

  delay(50);
}
