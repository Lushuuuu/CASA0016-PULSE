// PULSE CSI transmitter: runs on the SPARE ESP32 (board #2), powered from any USB port or power bank.
// It broadcasts a small ESP-NOW packet 100 times a second on Wi-Fi channel 6, from a fixed MAC
// address. The handheld (pulse_radar_csi.ino) measures the Wi-Fi channel (CSI) of these packets:
// people moving between or near the two boards change it.
// This follows Espressif's esp-csi "csi_send" example. Board: ESP32S3 Dev Module.
#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_now.h>

static const uint8_t CSI_CHANNEL = 6;
static const uint8_t TX_MAC[6] = {0x1a, 0x00, 0x00, 0x00, 0x00, 0x01};   // must match the receiver
static const uint8_t BCAST[6] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
static const uint32_t PERIOD_MS = 10;                                   // 100 packets per second

uint32_t seq = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);
  WiFi.mode(WIFI_STA);
  if (esp_wifi_set_mac(WIFI_IF_STA, TX_MAC) != ESP_OK)
    Serial.println("note: fixed MAC not accepted; the receiver will learn this board's MAC instead");
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_channel(CSI_CHANNEL, WIFI_SECOND_CHAN_NONE);
  esp_wifi_set_promiscuous(false);
  if (esp_now_init() != ESP_OK) { Serial.println("ESP-NOW init failed"); return; }
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, BCAST, 6);
  peer.channel = CSI_CHANNEL;
  peer.ifidx = WIFI_IF_STA;
  peer.encrypt = false;
  esp_now_add_peer(&peer);
  Serial.printf("PULSE CSI transmitter: channel %d, MAC %s, %u packets/s\n", CSI_CHANNEL,
                WiFi.macAddress().c_str(), (unsigned)(1000 / PERIOD_MS));
}

void loop() {
  static uint32_t next = 0;
  if (millis() >= next) {
    next = millis() + PERIOD_MS;
    uint8_t msg[12] = {'P', 'U', 'L', 'S', 'E'};
    memcpy(msg + 8, &seq, 4);
    esp_now_send(BCAST, msg, sizeof msg);
    seq++;
    if (seq % 500 == 0) Serial.printf("sent %lu packets\n", (unsigned long)seq);
  }
}
