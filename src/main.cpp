#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <ESP32Servo.h>
#include "radar_webpage.h"

// ============================================================================
// 1. WI-FI CONFIGURATION (SIMULTANEOUS SOFT-AP + OPTIONAL ROUTER STA)
// ============================================================================
// Always-on ESP32 Access Point (Professor can ALWAYS connect to this directly):
const char* AP_SSID = "ESP32-Radar-AP";
const char* AP_PASS = "radar1234";      // Must be >= 8 characters

// Optional Classroom / Hotspot Wi-Fi Router (Leave as "" to use AP only):
const char* STA_SSID = "Dhrey";
const char* STA_PASS = "Dhrey2712";

// ============================================================================
// 2. HARDWARE PIN CONFIGURATION (Verified Safe ESP32-WROOM-32 GPIOs)
// ============================================================================
const int PIN_SERVO  = 13;  // PWM Output
const int PIN_TRIG_1 = 25;  // Sensor 1 Trigger (Moved off strapping pin GPIO 12)
const int PIN_ECHO_1 = 14;  // Sensor 1 Echo (Use 1k/2k voltage divider if 5V HC-SR04)
const int PIN_TRIG_2 = 27;  // Sensor 2 Trigger
const int PIN_ECHO_2 = 26;  // Sensor 2 Echo (Use 1k/2k voltage divider if 5V HC-SR04)

// ============================================================================
// 3. MECHANICAL & ACOUSTIC SCANNING PARAMETERS
// ============================================================================
const int SERVO_MIN_DEG      = 5;     // Avoid mechanical end-stop stall at 0 deg
const int SERVO_MAX_DEG      = 175;   // Avoid mechanical end-stop stall at 180 deg
const int SERVO_STEP_DEG     = 2;     // Angular resolution per step
const int SENSOR_1_OFFSET    = 0;     // Front sensor alignment offset (deg)
const int SENSOR_2_OFFSET    = 180;   // Back sensor alignment offset (deg)
const int MIN_VALID_CM       = 2;     // HC-SR04 minimum physical blind zone
const int MAX_VALID_CM       = 250;   // Max reliable indoor detection range (cm)
const unsigned long ECHO_TIMEOUT_US    = 15000UL; // ~257 cm max wait (15 ms max)
const unsigned long SERVO_SETTLE_MS    = 25UL;    // Wait after servo step
const unsigned long CROSSTALK_GUARD_MS = 20UL;    // Acoustic decay pause between sensors

// ============================================================================
// 4. GLOBAL OBJECTS & NON-BLOCKING STATE MACHINE
// ============================================================================
WebServer httpServer(80);
WebSocketsServer wsServer(81);
Servo radarServo;

enum ScanState {
  STATE_MOVE_SERVO,
  STATE_PING_SENSOR_1,
  STATE_PING_SENSOR_2
};

ScanState currentState = STATE_MOVE_SERVO;
unsigned long stateTimerMs = 0;
unsigned long lastWifiCheckMs = 0;

int currentServoAngle = SERVO_MIN_DEG;
int sweepDirection    = 1; // +1 = forward, -1 = backward
uint32_t sequenceNum  = 0;

int lastDist1 = 0;
bool valid1   = false;
int lastDist2 = 0;
bool valid2   = false;

// ============================================================================
// 5. ULTRASONIC MEASUREMENT FUNCTION
// ============================================================================
int measureDistanceCm(int trigPin, int echoPin, bool &isValid) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  unsigned long durationUs = pulseIn(echoPin, HIGH, ECHO_TIMEOUT_US);
  if (durationUs == 0) {
    isValid = false;
    return 0;
  }

  int distanceCm = (int)((durationUs * 0.0343f) / 2.0f);
  if (distanceCm < MIN_VALID_CM || distanceCm > MAX_VALID_CM) {
    isValid = false;
    return 0;
  }

  isValid = true;
  return distanceCm;
}

// ============================================================================
// 6. WEBSOCKET & HTTP HANDLERS
// ============================================================================
void onWebSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
  if (type == WStype_CONNECTED) {
    IPAddress ip = wsServer.remoteIP(num);
    Serial.printf("[WS] Client #%u connected from %s\n", num, ip.toString().c_str());
  } else if (type == WStype_DISCONNECTED) {
    Serial.printf("[WS] Client #%u disconnected\n", num);
  }
}

void setupNetwork() {
  WiFi.mode(WIFI_AP_STA);

  // 1. Start Always-Available SoftAP
  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.println("\n==========================================");
  Serial.printf("[AP]  Wi-Fi Network: %s (Password: %s)\n", AP_SSID, AP_PASS);
  Serial.printf("[AP]  Professor Radar URL: http://%s\n", WiFi.softAPIP().toString().c_str());

  // 2. Optionally Connect to Classroom / Hotspot Router
  if (strlen(STA_SSID) > 0 && strcmp(STA_SSID, "YOUR_WIFI_SSID") != 0) {
    Serial.printf("[STA] Connecting to router: %s ", STA_SSID);
    WiFi.begin(STA_SSID, STA_PASS);
    unsigned long startAttempt = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 6000) {
      delay(250);
      Serial.print(".");
    }
    if (WiFi.status() == WL_CONNECTED) {
      Serial.printf("\n[STA] Connected! Router Radar URL: http://%s\n", WiFi.localIP().toString().c_str());
    } else {
      Serial.println("\n[STA] Router not reached; SoftAP mode remains active.");
    }
  }
  Serial.println("==========================================\n");

  // 3. HTTP Server routes
  httpServer.on("/", HTTP_GET, []() {
    httpServer.send_P(200, "text/html", RADAR_HTML);
  });
  httpServer.begin();

  // 4. WebSocket Server on Port 81
  wsServer.begin();
  wsServer.onEvent(onWebSocketEvent);
}

// ============================================================================
// 7. ARDUINO SETUP & NON-BLOCKING MAIN LOOP
// ============================================================================
void setup() {
  Serial.begin(115200);

  pinMode(PIN_TRIG_1, OUTPUT);
  pinMode(PIN_ECHO_1, INPUT);
  pinMode(PIN_TRIG_2, OUTPUT);
  pinMode(PIN_ECHO_2, INPUT);

  digitalWrite(PIN_TRIG_1, LOW);
  digitalWrite(PIN_TRIG_2, LOW);

  ESP32PWM::allocateTimer(0);
  radarServo.setPeriodHertz(50);
  radarServo.attach(PIN_SERVO, 500, 2400);
  radarServo.write(currentServoAngle);

  setupNetwork();
  stateTimerMs = millis();
}

void loop() {
  // Always service HTTP and WebSocket clients first
  httpServer.handleClient();
  wsServer.loop();

  unsigned long now = millis();

  // Non-blocking Radar Scanning State Machine
  switch (currentState) {
    case STATE_MOVE_SERVO:
      if (now - stateTimerMs >= SERVO_SETTLE_MS) {
        currentState = STATE_PING_SENSOR_1;
      }
      break;

    case STATE_PING_SENSOR_1:
      lastDist1 = measureDistanceCm(PIN_TRIG_1, PIN_ECHO_1, valid1);
      stateTimerMs = millis();
      currentState = STATE_PING_SENSOR_2;
      break;

    case STATE_PING_SENSOR_2:
      if (now - stateTimerMs >= CROSSTALK_GUARD_MS) {
        lastDist2 = measureDistanceCm(PIN_TRIG_2, PIN_ECHO_2, valid2);
        sequenceNum++;

        int angle1 = (currentServoAngle + SENSOR_1_OFFSET + 360) % 360;
        int angle2 = (currentServoAngle + SENSOR_2_OFFSET + 360) % 360;
        int rssi   = (WiFi.status() == WL_CONNECTED) ? WiFi.RSSI() : 0;

        // Broadcast JSON frame over WebSocket to Professor's Laptop
        char jsonBuf[220];
        snprintf(jsonBuf, sizeof(jsonBuf),
          "{\"seq\":%lu,\"ms\":%lu,\"servo\":%d,\"a1\":%d,\"d1\":%d,\"v1\":%d,"
          "\"a2\":%d,\"d2\":%d,\"v2\":%d,\"sMin\":%d,\"sMax\":%d,\"rssi\":%d,\"clients\":%u}",
          (unsigned long)sequenceNum, now, currentServoAngle,
          angle1, lastDist1, valid1 ? 1 : 0,
          angle2, lastDist2, valid2 ? 1 : 0,
          SERVO_MIN_DEG, SERVO_MAX_DEG, rssi, wsServer.connectedClients()
        );
        wsServer.broadcastTXT(jsonBuf);

        // Simultaneous USB Serial debug output for Student's Laptop
        Serial.printf("SEQ:%lu | SERVO:%3d deg | S1(%3d deg): %3d cm [%s] | S2(%3d deg): %3d cm [%s]\n",
          (unsigned long)sequenceNum, currentServoAngle,
          angle1, lastDist1, valid1 ? "OK" : "--",
          angle2, lastDist2, valid2 ? "OK" : "--"
        );

        // Advance servo to next angle
        currentServoAngle += (sweepDirection * SERVO_STEP_DEG);
        if (currentServoAngle >= SERVO_MAX_DEG) {
          currentServoAngle = SERVO_MAX_DEG;
          sweepDirection = -1;
        } else if (currentServoAngle <= SERVO_MIN_DEG) {
          currentServoAngle = SERVO_MIN_DEG;
          sweepDirection = 1;
        }

        radarServo.write(currentServoAngle);
        stateTimerMs = millis();
        currentState = STATE_MOVE_SERVO;
      }
      break;
  }

  // Periodic non-blocking Wi-Fi STA reconnect check (every 15 seconds)
  if (strlen(STA_SSID) > 0 && strcmp(STA_SSID, "YOUR_WIFI_SSID") != 0) {
    if (now - lastWifiCheckMs > 15000UL) {
      lastWifiCheckMs = now;
      if (WiFi.status() != WL_CONNECTED) {
        WiFi.reconnect();
      }
    }
  }
}
