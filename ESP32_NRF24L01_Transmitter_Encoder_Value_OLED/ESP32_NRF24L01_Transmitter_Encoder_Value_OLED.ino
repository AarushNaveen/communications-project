#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// === OLED Config ===
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

#define CE_PIN 4
#define CSN_PIN 5
RF24 radio(CE_PIN, CSN_PIN);


const byte address[6] = "00001";

// === Encoder Pins ===
#define CLK 26
#define DT 27
#define SW 33

int counter = 0;
int currentStateCLK;
int lastStateCLK;
String currentDir = "";
unsigned long lastButtonPress = 0;

void setup() {
  Serial.begin(9600);

  // === Encoder Setup ===
  pinMode(CLK, INPUT);
  pinMode(DT, INPUT);
  pinMode(SW, INPUT_PULLUP);
  lastStateCLK = digitalRead(CLK);

  // === OLED Init ===
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("OLED init failed"));
    while (true);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Starting...");
  display.display();
  delay(1000);

  // === nRF24L01 Init ===
  radio.begin();
  radio.setPALevel(RF24_PA_LOW);
  radio.setChannel(100);
  radio.setDataRate(RF24_250KBPS);
  radio.openWritingPipe(address);
  radio.stopListening();

  Serial.println("Transmitter Ready");
  showOnOLED("Waiting", "for input");
}

void loop() {
  currentStateCLK = digitalRead(CLK);

  if (currentStateCLK != lastStateCLK && currentStateCLK == 1) {
    if (digitalRead(DT) != currentStateCLK) {
      counter--;
      currentDir = "CCW";
    } else {
      counter++;
      currentDir = "CW";
    }

    Serial.print("Dir: ");
    Serial.print(currentDir);
    Serial.print(" | Counter: ");
    Serial.println(counter);

    // Send via nRF24
    radio.write(&counter, sizeof(counter));

    // Show on OLED
    showOnOLED(currentDir, String(counter));
  }

  lastStateCLK = currentStateCLK;

  // Optional: Button press
  int btnState = digitalRead(SW);
  if (btnState == LOW && millis() - lastButtonPress > 200) {
    Serial.println("Encoder button pressed");
    showOnOLED("Button", "Pressed!");
    lastButtonPress = millis();
    delay(500);  // Short display time
    showOnOLED(currentDir, String(counter));
  }

  delay(1);
}

// === Helper: Display Encoder Info ===
void showOnOLED(String label, String value) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Direction:");
  display.setTextSize(2);
  display.setCursor(0, 16);
  display.println(label);
  display.setTextSize(1);
  display.setCursor(0, 40);
  display.println("Counter:");
  display.setTextSize(2);
  display.setCursor(0, 50);
  display.println(value);
  display.display();
}
