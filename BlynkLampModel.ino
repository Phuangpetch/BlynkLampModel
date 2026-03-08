#define BLYNK_TEMPLATE_ID "TMPL6IBJHG45N"
#define BLYNK_TEMPLATE_NAME "Lamp"
#define BLYNK_AUTH_TOKEN "_M7H__ovfX5uB0uHCRJeGil694DuCc2W"

#define BLYNK_PRINT Serial

#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

char ssid[] = "internet";
char pass[] = "123456789";

#define SOUND_PIN D6
#define RELAY_PIN D5

#define CLAP_TIMEOUT_MS    3000
#define CLAP_DEBOUNCE_MS    250
#define REQUIRED_CLAPS        3
#define DASH_WIDTH           54
#define LCD_WIDTH            16

LiquidCrystal_I2C lcd(0x27, 16, 2);

bool relayState = false;
int clapCount = 0;

unsigned long firstClapTime = 0;
unsigned long lastClapTime = 0;

bool lastSensorState = HIGH;

// ==========================================================
// Serial center helpers
// ==========================================================
String makeLine(char ch, int len) {
  String s = "";
  for (int i = 0; i < len; i++) s += ch;
  return s;
}

String centerText(String text, int width) {
  if (text.length() >= width) return text.substring(0, width);

  int leftPad = (width - text.length()) / 2;
  int rightPad = width - text.length() - leftPad;

  String out = "";
  for (int i = 0; i < leftPad; i++) out += " ";
  out += text;
  for (int i = 0; i < rightPad; i++) out += " ";
  return out;
}

void printBoxLine(String text) {
  Serial.print("|");
  Serial.print(centerText(text, DASH_WIDTH - 2));
  Serial.println("|");
}

void printBorder() {
  Serial.println("+" + makeLine('-', DASH_WIDTH - 2) + "+");
}

void printKeyValueCentered(String key, String value) {
  String text = key + " : " + value;
  printBoxLine(text);
}

void printSectionTitle(String title) {
  printBorder();
  printBoxLine(title);
  printBorder();
}

// ==========================================================
// LCD center helpers
// ==========================================================
String fitLCD(String text) {
  if (text.length() > LCD_WIDTH) {
    return text.substring(0, LCD_WIDTH);
  }
  return text;
}

String centerLCD(String text) {
  text = fitLCD(text);

  int spaces = (LCD_WIDTH - text.length()) / 2;
  String out = "";

  for (int i = 0; i < spaces; i++) out += " ";
  out += text;

  while (out.length() < LCD_WIDTH) out += " ";
  return out;
}

void showLCDRaw(const String &line1, const String &line2) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(fitLCD(line1));
  lcd.setCursor(0, 1);
  lcd.print(fitLCD(line2));
}

void showLCDCentered(const String &line1, const String &line2) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(centerLCD(line1));
  lcd.setCursor(0, 1);
  lcd.print(centerLCD(line2));
}

void showWaitingScreen() {
  if (relayState) {
    showLCDCentered("WAITING CLAP...", "RELAY : ON");
  } else {
    showLCDCentered("WAITING CLAP...", "RELAY : OFF");
  }
}

void showWifiInfoOnLCD() {
  showLCDCentered("SSID:internet", "PASS:123456789");
  delay(2000);

  showLCDCentered("CONNECT WIFI", "SSID:internet");
  delay(1200);
}

// ==========================================================
// Relay helpers
// ==========================================================
void applyRelayOutput() {
  digitalWrite(RELAY_PIN, relayState ? LOW : HIGH);
}

void printRelayStatus(const String &source) {
  printSectionTitle("RELAY STATUS");
  printKeyValueCentered("SOURCE", source);
  printKeyValueCentered("RELAY", relayState ? "ON" : "OFF");
  printBorder();
}

void updateRelayFromSource(const String &source) {
  applyRelayOutput();
  Blynk.virtualWrite(V1, relayState ? 1 : 0);
  printRelayStatus(source);

  if (relayState) {
    showLCDCentered("RELAY : ON", source);
  } else {
    showLCDCentered("RELAY : OFF", source);
  }

  delay(1000);
  showWaitingScreen();
}

// ==========================================================
// Blynk control
// ==========================================================
BLYNK_WRITE(V1) {
  int value = param.asInt();

  printSectionTitle("BLYNK COMMAND");
  printKeyValueCentered("V1", String(value));
  printBorder();

  if (value == 1) {
    relayState = true;
    updateRelayFromSource("BLYNK ON");
  } else {
    relayState = false;
    updateRelayFromSource("BLYNK OFF");
  }
}

// ==========================================================
// Setup
// ==========================================================
void setup() {
  Serial.begin(115200);

  pinMode(SOUND_PIN, INPUT);
  pinMode(RELAY_PIN, OUTPUT);

  relayState = false;
  applyRelayOutput();

  lcd.begin();
  lcd.backlight();

  printSectionTitle("ESP8266 CLAP + BLYNK LAMP");
  printKeyValueCentered("SOUND PIN", "D6");
  printKeyValueCentered("RELAY PIN", "D5 ACTIVE LOW");
  printKeyValueCentered("BLYNK PIN", "V1");
  printKeyValueCentered("RULE", "3 CLAPS IN 3 SECONDS");
  printBorder();

  printSectionTitle("WIFI CONFIG");
  printKeyValueCentered("SSID", String(ssid));
  printKeyValueCentered("PASS", String(pass));
  printBorder();

  showLCDCentered("SYSTEM START", "CHECK SERIAL");
  delay(1200);

  showWifiInfoOnLCD();

  printSectionTitle("CONNECTING WIFI");
  printKeyValueCentered("SSID", String(ssid));
  printBorder();

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  printSectionTitle("SYSTEM READY");
  printKeyValueCentered("WIFI", "CONNECTED");
  printKeyValueCentered("IP", WiFi.localIP().toString());
  printKeyValueCentered("BLYNK", "CONNECTED");
  printKeyValueCentered("RELAY", "OFF");
  printBorder();

  Blynk.virtualWrite(V1, 0);

  showLCDCentered("BLYNK CONNECTED", "RELAY : OFF");
  delay(1200);
  showWaitingScreen();
}

// ==========================================================
// Main loop
// ==========================================================
void loop() {
  Blynk.run();

  bool sensorState = digitalRead(SOUND_PIN);
  unsigned long now = millis();

  if (clapCount >= 1 && now - firstClapTime > CLAP_TIMEOUT_MS) {
    printSectionTitle("CLAP TIMEOUT");
    printKeyValueCentered("STATUS", "MORE THAN 3 SECONDS");
    printKeyValueCentered("ACTION", "RESET CLAP COUNT");
    printBorder();

    clapCount = 0;

    if (relayState) {
      showLCDCentered("TIMEOUT", "RELAY : ON");
    } else {
      showLCDCentered("TIMEOUT", "RELAY : OFF");
    }

    delay(700);
    showWaitingScreen();
  }

  if (lastSensorState == HIGH && sensorState == LOW) {
    if (now - lastClapTime > CLAP_DEBOUNCE_MS) {
      lastClapTime = now;
      clapCount++;

      printSectionTitle("CLAP DETECTED");
      printKeyValueCentered("CLAP COUNT", String(clapCount));

      if (clapCount == 1) {
        firstClapTime = now;
        printKeyValueCentered("FIRST CLAP", "ACCEPTED");
        printKeyValueCentered("NEXT STEP", "WAIT CLAP 2");
        printBorder();

        if (relayState) {
          showLCDCentered("CLAP 1 DETECTED", "RELAY : ON");
        } else {
          showLCDCentered("CLAP 1 DETECTED", "RELAY : OFF");
        }
      }
      else if (clapCount == 2) {
        printKeyValueCentered("SECOND CLAP", "ACCEPTED");
        printKeyValueCentered("NEXT STEP", "WAIT CLAP 3");
        printBorder();

        if (relayState) {
          showLCDCentered("CLAP 2 DETECTED", "RELAY : ON");
        } else {
          showLCDCentered("CLAP 2 DETECTED", "RELAY : OFF");
        }
      }
      else if (clapCount == REQUIRED_CLAPS) {
        if (now - firstClapTime <= CLAP_TIMEOUT_MS) {
          printKeyValueCentered("THIRD CLAP", "ACCEPTED");
          printKeyValueCentered("RESULT", "TRIPLE CLAP SUCCESS");
          printBorder();

          relayState = !relayState;
          updateRelayFromSource("TRIPLE CLAP");
        } else {
          printKeyValueCentered("THIRD CLAP", "TOO LATE");
          printKeyValueCentered("RESULT", "RELAY NOT CHANGED");
          printBorder();

          if (relayState) {
            showLCDCentered("CLAP TOO LATE", "RELAY : ON");
          } else {
            showLCDCentered("CLAP TOO LATE", "RELAY : OFF");
          }

          delay(1000);
          showWaitingScreen();
        }

        clapCount = 0;
      } else {
        printKeyValueCentered("EXTRA CLAP", "IGNORED");
        printBorder();
        clapCount = 0;
        showWaitingScreen();
      }
    }
  }

  lastSensorState = sensorState;
}
