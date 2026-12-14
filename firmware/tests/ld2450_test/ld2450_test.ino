// PULSE bench test 1: HLK-LD2450 radar on the breadboard.
// Pins are the same as on the PCB (v0.2): radar TX -> GPIO16, radar RX <- GPIO15, 256000 baud.
// Prints up to 3 targets about 5 times a second: x = left/right, y = distance in front (mm),
// v = speed (cm/s). Every 5 s it also prints how many bytes and good frames have arrived.
#include <Arduino.h>

static const int LD2450_RX_PIN = 16;   // ESP32 receives here (wire from radar TX)
static const int LD2450_TX_PIN = 15;   // ESP32 sends here (wire to radar RX)
HardwareSerial radar(2);

uint8_t frame[30];
int idx = 0;
unsigned long bytesIn = 0, goodFrames = 0, lastPrint = 0, lastStat = 0;

// LD2450 values: top bit set = positive, the other 15 bits are the size
int decode(uint16_t raw) {
  int v = raw & 0x7FFF;
  return (raw & 0x8000) ? v : -v;
}

void printFrame() {
  goodFrames++;
  if (millis() - lastPrint < 200) return;
  lastPrint = millis();
  Serial.printf("[%7lu ms]", millis());
  for (int t = 0; t < 3; t++) {
    const uint8_t *p = frame + 4 + t * 8;
    uint16_t rx = p[0] | (p[1] << 8), ry = p[2] | (p[3] << 8), rs = p[4] | (p[5] << 8);
    uint16_t res = p[6] | (p[7] << 8);
    if (rx == 0 && ry == 0 && rs == 0 && res == 0) {
      Serial.printf("  T%d: -", t + 1);
    } else {
      Serial.printf("  T%d: x=%5d mm y=%5d mm v=%4d cm/s", t + 1, decode(rx), decode(ry), decode(rs));
    }
  }
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("PULSE LD2450 test: radar TX->GPIO16, radar RX->GPIO15, 256000 baud");
  radar.begin(256000, SERIAL_8N1, LD2450_RX_PIN, LD2450_TX_PIN);
}

void loop() {
  static const uint8_t header[4] = {0xAA, 0xFF, 0x03, 0x00};
  while (radar.available()) {
    uint8_t b = radar.read();
    bytesIn++;
    if (idx < 4) {                       // look for the frame header AA FF 03 00
      if (b == header[idx]) frame[idx++] = b;
      else if (b == 0xAA) { frame[0] = b; idx = 1; }
      else idx = 0;
      continue;
    }
    frame[idx++] = b;
    if (idx == 30) {                     // 4 header + 3 x 8 target bytes + 2 tail (55 CC)
      if (frame[28] == 0x55 && frame[29] == 0xCC) printFrame();
      idx = 0;
    }
  }
  if (millis() - lastStat > 5000) {
    lastStat = millis();
    Serial.printf("-- %lu bytes, %lu good frames so far\n", bytesIn, goodFrames);
    if (bytesIn == 0) Serial.println("-- no data: check radar 5V/GND, and radar TX -> GPIO16");
  }
}
