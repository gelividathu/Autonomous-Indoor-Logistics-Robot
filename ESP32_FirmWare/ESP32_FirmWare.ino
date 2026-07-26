#include <WiFi.h>
#include <SPI.h>
#include <MFRC522.h>

/* --- 1. CONFIGURATION & NETWORK --- */
const char* ssid = "Wifi-SSID";
const char* password = "Wifi-Password";
WiFiServer server(80);

/* --- 2. PIN DEFINITIONS --- */
const int ENA=15, IN1=2, IN2=4, ENB=14, IN3=27, IN4=26, buzzer=25;
const int irPins[5] = {33, 32, 35, 34, 39}; // 5-Channel IR Array
const int trigPin = 13, echoPin = 12;       // Ultrasonic Eyes

#define SS_PIN 5
#define RST_PIN 22
MFRC522 rfid(SS_PIN, RST_PIN);              // RFID Scanner

/* --- 3. GLOBAL STATE VARIABLES --- */
bool isMoving = false;
String lastUID = "None";
int baseSpeedL = 210; 
int baseSpeedR = 170; 

void setup() {
  Serial.begin(115200);
  pinMode(ENA, OUTPUT); pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(trigPin, OUTPUT); pinMode(echoPin, INPUT); pinMode(buzzer, OUTPUT);
  for(int i=0; i<5; i++) pinMode(irPins[i], INPUT);
  
  SPI.begin(); rfid.PCD_Init();
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { delay(500); }
  server.begin();
  Serial.println(WiFi.localIP()); // Prints the address for the Python script
}

void loop() {
  /* --- PART A: RFID LOCALIZATION (Constant Monitoring) --- */
  if (rfid.PICC_IsNewCardPresent() && rfid.PICC_ReadCardSerial()) {
    lastUID = "";
    for (byte i = 0; i < rfid.uid.size; i++) {
      lastUID += String(rfid.uid.uidByte[i] < 0x10 ? "0" : "");
      lastUID += String(rfid.uid.uidByte[i], HEX);
    }
    lastUID.toUpperCase();
    rfid.PICC_HaltA();
  }

  /* --- PART B: WEB API (Receiving Strategic Commands from laptop) --- */
  WiFiClient client = server.available();
  if (client) {
    String req = client.readStringUntil('\r');
    if (req.indexOf("/GO") != -1) isMoving = true;
    if (req.indexOf("/LEFT") != -1) executeTurn(3);  // Turn 90 Left
    if (req.indexOf("/RIGHT") != -1) executeTurn(1); // Turn 90 Right
    if (req.indexOf("/180") != -1) executeTurn(2);   // Turn 180 (Reroute)
    if (req.indexOf("/STOP") != -1) { isMoving = false; stopBot(); }
    
    // Calculate sonar distance to report back
    float sonarDist = getDist();

    // Send Data back to Mac in JSON format
    client.println("HTTP/1.1 200 OK\nContent-Type: application/json\nConnection: close\n");
    client.printf("{\"rfid\":\"%s\", \"moving\":%s, \"sonar\":%.2f}", lastUID.c_str(), isMoving ? "true" : "false", sonarDist);
    client.stop();
  }

  /* --- PART C: LINE FOLLOWING REFLEXES --- */
  if (isMoving) {
    float d = getDist();
    // Safety check: Stop if obstacle detected and notify the Mac in next poll
    if (d < 15) { 
      stopBot(); 
    } else {
      int s2=digitalRead(irPins[1]), s3=digitalRead(irPins[2]), s4=digitalRead(irPins[3]);
      
      // Node Detection (Crossbar hits center 3 sensors)
      if (s2==0 && s3==0 && s4==0) { 
        stopBot(); isMoving = false;
        digitalWrite(buzzer, HIGH); delay(100); digitalWrite(buzzer, LOW);
      } 
      // Standard PID-lite Line Following
      else if (s3 == 0) moveForward(baseSpeedL, baseSpeedR);
      else if (s2 == 0) turnLeft(220);
      else if (s4 == 0) turnRight(220);
      else stopBot();
    }
  }
}

/* --- PART D: MANEUVER EXECUTION (The Physical Movements) --- */
void executeTurn(int type) {
  moveForward(180, 180); delay(350); // Nudge forward to center wheels over node
  if (type == 1) { // 90 Right
    analogWrite(ENA, 255); digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
    analogWrite(ENB, 255); digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH);
  } else if (type == 3) { // 90 Left
    analogWrite(ENA, 255); digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH);
    analogWrite(ENB, 255); digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  } else if (type == 2) { // 180 Turn (U-Turn)
    analogWrite(ENA, 255); digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH);
    analogWrite(ENB, 255); digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
    delay(800);
  }
  delay(400); while(digitalRead(irPins[2]) == 1); // Spin until line is found
  stopBot(); 
  if (type != 2) isMoving = true; // Auto-resume if it was a 90-degree navigation turn
}

/* --- PART E: SENSOR & MOTOR UTILITIES --- */
float getDist() {
  digitalWrite(trigPin, LOW); delayMicroseconds(2);
  digitalWrite(trigPin, HIGH); delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long d = pulseIn(echoPin, HIGH, 25000);
  return (d <= 0) ? 999 : d * 0.034 / 2;
}
void moveForward(int l, int r) { analogWrite(ENA, l); digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW); analogWrite(ENB, r); digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW); }
void turnLeft(int s) { analogWrite(ENA, s); digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH); analogWrite(ENB, s); digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW); }
void turnRight(int s) { analogWrite(ENA, s); digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW); analogWrite(ENB, s); digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH); }
void stopBot() { digitalWrite(IN1, HIGH); digitalWrite(IN2, HIGH); digitalWrite(IN3, HIGH); digitalWrite(IN4, HIGH); analogWrite(ENA, 0); analogWrite(ENB, 0); }