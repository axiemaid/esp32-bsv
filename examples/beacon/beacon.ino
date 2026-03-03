/**
 * beacon.ino — Broadcast pubkey + address over ESP-NOW every second
 */

#include <esp_now.h>
#include <WiFi.h>
#include "../../lib/bsv_keys.h"
#include "../../lib/bsv_address.h"

#define BEACON_INTERVAL 1000

struct __attribute__((packed)) BsvBeacon {
  uint8_t magic;            // 'K'
  uint8_t pubkey[33];
  char address[35];         // null-terminated BSV address
};

uint8_t broadcastMAC[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
esp_now_peer_info_t bcastPeer;
unsigned long lastBeacon = 0;
BsvBeacon beacon;

void setup() {
  Serial.begin(115200);
  delay(1000);

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  if (!bsv_keys_init()) { Serial.println("crypto init failed"); return; }
  if (!bsv_keys_load()) {
    bsv_keys_generate();
    bsv_keys_save();
    Serial.println("New key generated");
  }

  // Prepare beacon payload
  beacon.magic = 'K';
  memcpy(beacon.pubkey, bsv_keys_get_pubkey(), 33);
  bsv_address_from_pubkey(beacon.pubkey, beacon.address, sizeof(beacon.address));

  Serial.print("Broadcasting: ");
  Serial.println(beacon.address);

  if (esp_now_init() != ESP_OK) { Serial.println("ESP-NOW init failed"); return; }
  memset(&bcastPeer, 0, sizeof(bcastPeer));
  memcpy(bcastPeer.peer_addr, broadcastMAC, 6);
  bcastPeer.encrypt = false;
  esp_now_add_peer(&bcastPeer);
}

void loop() {
  if (millis() - lastBeacon >= BEACON_INTERVAL) {
    lastBeacon = millis();
    esp_now_send(broadcastMAC, (uint8_t *)&beacon, sizeof(beacon));
  }
  delay(1);
}
