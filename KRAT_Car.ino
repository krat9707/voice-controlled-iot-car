// KRAT ESP-12E car controller. GPIO numbers below are NOT NodeMCU D labels.
// Open this file in Arduino IDE with both .h files in the same folder.
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <EEPROM.h>
#include <stddef.h>
#include "DriveCore.h"
#include "ControlPage.h"

const char* WIFI_NAME = "krat_iot_car";
const char* WIFI_PASSWORD = "askkratforpassword";
const uint8_t ENA = 4, IN1 = 0, IN2 = 14;
const uint8_t IN3 = 12, IN4 = 13, ENB = 15;
const uint32_t SETTINGS_MAGIC = 0x4B524131;
ESP8266WebServer server(80);
DriveCore drive;
uint32_t sessionCounter = 0;
int writtenA = 999, writtenB = 999;

struct __attribute__((packed)) SavedSettings {
  uint32_t magic;
  uint8_t version, aIsLeft, invertA, invertB, leftPercent, rightPercent;
  uint32_t checksum;
};

uint32_t checksum(const SavedSettings& value) {
  uint32_t hash = 2166136261UL;
  const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&value);
  for (size_t i = 0; i < offsetof(SavedSettings, checksum); ++i)
    hash = (hash ^ bytes[i]) * 16777619UL;
  return hash;
}

void loadSettings() {
  SavedSettings value{};
  EEPROM.get(0, value);
  if (value.magic != SETTINGS_MAGIC || value.version != 1 ||
      value.aIsLeft > 1 || value.invertA > 1 || value.invertB > 1 ||
      value.leftPercent > 100 || value.rightPercent > 100 ||
      value.checksum != checksum(value)) return;
  drive.settings.aIsLeft = value.aIsLeft;
  drive.settings.invertA = value.invertA;
  drive.settings.invertB = value.invertB;
  drive.settings.leftPercent = value.leftPercent;
  drive.settings.rightPercent = value.rightPercent;
}

bool persistSettings(const CoreSettings& config) {
  SavedSettings value{};
  value.magic = SETTINGS_MAGIC;
  value.version = 1;
  value.aIsLeft = config.aIsLeft;
  value.invertA = config.invertA;
  value.invertB = config.invertB;
  value.leftPercent = config.leftPercent;
  value.rightPercent = config.rightPercent;
  value.checksum = checksum(value);
  EEPROM.put(0, value);
  return EEPROM.commit();
}

void writeMotor(uint8_t enable, uint8_t first, uint8_t second,
                int value, bool positiveFirst, int& previous) {
  if (previous == value) return;
  // Disable PWM before changing direction pins.
  analogWrite(enable, 0);
  if (!value) {
    digitalWrite(first, LOW);
    digitalWrite(second, LOW);
  } else {
    const bool firstHigh = (value > 0) == positiveFirst;
    digitalWrite(first, firstHigh ? HIGH : LOW);
    digitalWrite(second, firstHigh ? LOW : HIGH);
    analogWrite(enable, value < 0 ? -value : value);
  }
  previous = value;
}

void writeOutputs() {
  // Recovered forward polarity: A = HIGH/LOW; B = LOW/HIGH.
  const int a = drive.settings.invertA ? -drive.a.current : drive.a.current;
  const int b = drive.settings.invertB ? -drive.b.current : drive.b.current;
  writeMotor(ENA, IN1, IN2, a, true, writtenA);
  writeMotor(ENB, IN3, IN4, b, false, writtenB);
}

void json(int code, const String& body) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", body);
}
void error(int code, const char* message) {
  json(code, String("{\"error\":\"") + message + "\"}");
}

// Reject missing, fractional, signed/overflowing sequence IDs and junk strings.
bool readUnsigned(const char* name, uint32_t& result) {
  if (!server.hasArg(name)) return false;
  const String text = server.arg(name);
  if (!text.length() || text.length() > 10) return false;
  uint32_t number = 0;
  for (size_t i = 0; i < text.length(); ++i) {
    const char c = text[i];
    if (c < '0' || c > '9') return false;
    const uint32_t digit = c - '0';
    if (number > (0xFFFFFFFFUL - digit) / 10) return false;
    number = number * 10 + digit;
  }
  result = number;
  return true;
}

bool readInt(const char* name, int low, int high, int& result) {
  if (!server.hasArg(name)) return false;
  const String text = server.arg(name);
  if (!text.length() || text.length() > 5) return false;
  size_t i = text[0] == '-' ? 1 : 0;
  if (i == text.length()) return false;
  int number = 0;
  for (; i < text.length(); ++i) {
    if (text[i] < '0' || text[i] > '9') return false;
    number = number * 10 + text[i] - '0';
  }
  if (text[0] == '-') number = -number;
  if (number < low || number > high) return false;
  result = number;
  return true;
}

bool authorize(uint32_t& id, uint32_t& sequence) {
  drive.tick(millis());
  writeOutputs();
  if (!readUnsigned("sid", id) || !readUnsigned("seq", sequence)) {
    error(400, "Missing or invalid session/sequence");
    return false;
  }
  if (!drive.accepts(id, sequence)) {
    error(409, "Old command or controller disconnected; reconnect");
    return false;
  }
  return true;
}

String statusBody() {
  String body;
  body.reserve(320);
  body = "{\"ok\":true,\"a\":";
  body += drive.a.current;
  body += ",\"b\":";
  body += drive.b.current;
  body += ",\"reason\":\"";
  body += drive.reason;
  body += "\",\"active\":";
  body += drive.active() ? "true" : "false";
  body += ",\"config\":{\"aIsLeft\":";
  body += drive.settings.aIsLeft ? "true" : "false";
  body += ",\"invertA\":";
  body += drive.settings.invertA ? "true" : "false";
  body += ",\"invertB\":";
  body += drive.settings.invertB ? "true" : "false";
  body += ",\"leftPercent\":";
  body += drive.settings.leftPercent;
  body += ",\"rightPercent\":";
  body += drive.settings.rightPercent;
  body += "}}";
  return body;
}

void handleConnect() {
  // A new page takes control and stops any previously connected page.
  if (++sessionCounter == 0) ++sessionCounter;
  drive.connect(sessionCounter, millis());
  writeOutputs();
  String body = statusBody();
  body.remove(body.length() - 1);
  body += ",\"sid\":";
  body += sessionCounter;
  body += '}';
  json(200, body);
}

void handleDrive() {
  uint32_t id, sequence;
  if (!authorize(id, sequence)) return;
  int x, y;
  const String mode = server.arg("mode");
  if (!readInt("x", -255, 255, x) || !readInt("y", -255, 255, y) ||
      (mode != "drive" && mode != "test") || (mode == "test" && x && y)) {
    drive.halt("Invalid command", millis());
    drive.lastSequence = sequence;
    writeOutputs();
    error(400, "Invalid motor command");
    return;
  }
  if (!drive.drive(id, sequence, x, y, mode == "test", millis())) {
    writeOutputs();
    error(409, "Controller disconnected; reconnect");
    return;
  }
  writeOutputs();
  json(200, statusBody());
}

void handleEmergencyStop() {
  // A scoped fallback stop cannot kill a newer controller session.
  uint32_t id = 0;
  if (server.hasArg("sid") && (!readUnsigned("sid", id) || id != drive.session)) {
    json(200, "{\"ok\":true,\"ignored\":true}");
    return;
  }
  drive.halt("Emergency stop - reconnect", millis(), true);
  writeOutputs();
  json(200, statusBody());
}

void handleSettings() {
  uint32_t id, sequence;
  if (!authorize(id, sequence)) return;
  if (drive.active()) {
    error(409, "Release all controls before saving");
    return;
  }
  int side, flipA, flipB, left, right;
  if (!readInt("aIsLeft", 0, 1, side) || !readInt("invertA", 0, 1, flipA) ||
      !readInt("invertB", 0, 1, flipB) ||
      !readInt("leftPercent", 0, 100, left) ||
      !readInt("rightPercent", 0, 100, right)) {
    error(400, "Invalid settings");
    return;
  }
  drive.lastSequence = sequence;
  drive.halt("Stopped", millis());
  writeOutputs();
  CoreSettings next;
  next.aIsLeft = side;
  next.invertA = flipA;
  next.invertB = flipB;
  next.leftPercent = left;
  next.rightPercent = right;
  if (!persistSettings(next)) {
    error(500, "Could not save settings");
    return;
  }
  drive.settings = next;
  json(200, statusBody());
}

void setup() {
  Serial.begin(115200);
  // Disable both enables first. External boot-time pin levels still matter.
  digitalWrite(ENA, LOW);
  digitalWrite(ENB, LOW);
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  analogWriteRange(255);
  analogWriteFreq(1000);
  drive.halt("Stopped", millis(), true);
  writeOutputs();
  EEPROM.begin(64);
  loadSettings();
  sessionCounter = ESP.random();
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
  const IPAddress ip(192, 168, 4, 1), mask(255, 255, 255, 0);
  const bool ipOK = WiFi.softAPConfig(ip, ip, mask);
  const bool apOK = WiFi.softAP(WIFI_NAME, WIFI_PASSWORD, 1, false, 4);
  Serial.printf("\nKRAT car | AP: %s | IP config: %s\n", apOK ? "OK" : "FAILED", ipOK ? "OK" : "FAILED");
  Serial.print("Open http://");
  Serial.println(WiFi.softAPIP());
  server.on("/", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/html; charset=utf-8", CONTROL_PAGE);
  });
  server.on("/api/connect", HTTP_POST, handleConnect);
  server.on("/api/drive", HTTP_POST, handleDrive);
  server.on("/api/stop", HTTP_POST, handleEmergencyStop);
  server.on("/api/settings", HTTP_POST, handleSettings);
  server.on("/api/status", HTTP_GET, []() { json(200, statusBody()); });
  server.onNotFound([]() { error(404, "Not found"); });
  server.begin();
}

void loop() {
  // Check before AND after HTTP handling. Drive requests check again internally.
  drive.tick(millis());
  writeOutputs();
  server.handleClient();
  drive.tick(millis());
  writeOutputs();
  yield();
}
