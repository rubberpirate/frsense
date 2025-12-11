#include <Adafruit_Fingerprint.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

HardwareSerial mySerial(2);
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&mySerial);

#define BUZZER 25

String names[128];

void showScreen(String line1, String line2) {
  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(0, 10);
  display.println(line1);
  display.setTextSize(1);
  display.setCursor(0, 40);
  display.println(line2);
  display.display();
}

void beepSuccess() {
  tone(BUZZER, 2000, 100);
  delay(150);
  tone(BUZZER, 2500, 100);
}

void beepError() {
  tone(BUZZER, 400, 300);
}

void enrollFinger(int id, String name) {
  Serial.println("Enrolling ID: " + String(id) + " Name: " + name);
  showScreen("Enroll: " + name, "Place finger");
  
  int p = -1;
  while (p != FINGERPRINT_OK) {
    p = finger.getImage();
    delay(50);
  }
  
  p = finger.image2Tz(1);
  if (p != FINGERPRINT_OK) {
    showScreen("Error", "Try again");
    delay(2000);
    showScreen("System Ready", "Place finger");
    return;
  }
  
  showScreen("Remove", "finger");
  delay(2000);
  
  while (finger.getImage() != FINGERPRINT_NOFINGER) {
    delay(50);
  }
  
  showScreen("Place same", "finger again");
  p = -1;
  while (p != FINGERPRINT_OK) {
    p = finger.getImage();
    delay(50);
  }
  
  p = finger.image2Tz(2);
  if (p != FINGERPRINT_OK) {
    showScreen("Error", "Try again");
    delay(2000);
    showScreen("System Ready", "Place finger");
    return;
  }
  
  p = finger.createModel();
  if (p != FINGERPRINT_OK) {
    showScreen("No match", "Try again");
    delay(2000);
    showScreen("System Ready", "Place finger");
    return;
  }
  
  p = finger.storeModel(id);
  if (p == FINGERPRINT_OK) {
    names[id] = name;
    Serial.println("Success!");
    showScreen("Enrolled!", name);
    beepSuccess();
    delay(2000);
    showScreen("System Ready", "Place finger");
  } else {
    showScreen("Error", "Storage fail");
    delay(2000);
    showScreen("System Ready", "Place finger");
  }
}

void getFingerprintID() {
  int p = finger.getImage();
  if (p != FINGERPRINT_OK) return;
  
  p = finger.image2Tz();
  if (p != FINGERPRINT_OK) return;
  
  p = finger.fingerSearch();
  
  if (p == FINGERPRINT_OK) {
    String name = names[finger.fingerID];
    if (name.length() == 0) name = "ID: " + String(finger.fingerID);
    
    Serial.println("Match: " + name);
    showScreen("Welcome!", name);
    beepSuccess();
    delay(3000);
    showScreen("System Ready", "Place finger");
  } else if (p == FINGERPRINT_NOTFOUND) {
    Serial.println("Not found");
    showScreen("Not Found", "Try again");
    beepError();
    delay(2000);
    showScreen("System Ready", "Place finger");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER, OUTPUT);
  
  Serial.println("Testing sensor...");
  
  // Try 57600 first
  mySerial.begin(57600, SERIAL_8N1, 16, 17);
  delay(500);
  
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED failed");
    while(1);
  }
  
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(1);
  display.setCursor(0,0);
  display.println("Initializing...");
  display.display();
  
  if (finger.verifyPassword()) {
    Serial.println("Sensor OK at 57600");
    showScreen("System Ready", "Place finger");
  } else {
    Serial.println("57600 failed, trying 9600...");
    mySerial.end();
    mySerial.begin(9600, SERIAL_8N1, 16, 17);
    delay(500);
    
    if (finger.verifyPassword()) {
      Serial.println("Sensor OK at 9600");
      showScreen("System Ready", "Place finger");
    } else {
      Serial.println("Sensor not found!");
      Serial.println("Check: 5V power, RX/TX wires");
      showScreen("Sensor Error", "Check wiring");
      while(1);
    }
  }
  
  Serial.println("\nReady! Use: ENROLL,ID,Name");
  Serial.println("Example: ENROLL,1,John");
}

void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    
    if (cmd.startsWith("ENROLL")) {
      int firstComma = cmd.indexOf(',');
      int secondComma = cmd.indexOf(',', firstComma + 1);
      
      if (firstComma > 0 && secondComma > 0) {
        int id = cmd.substring(firstComma + 1, secondComma).toInt();
        String name = cmd.substring(secondComma + 1);
        
        if (id >= 1 && id <= 127 && name.length() > 0) {
          enrollFinger(id, name);
        } else {
          Serial.println("Invalid format");
        }
      } else {
        Serial.println("Use: ENROLL,ID,Name");
        Serial.println("Example: ENROLL,1,John");
      }
    }
  }
  
  getFingerprintID();
  delay(50);
}
