/**
 * keygen.ino — Generate BSV keypair, save to NVS, print address
 */

#include "../../lib/bsv_keys.h"
#include "../../lib/bsv_address.h"

void printHex(const uint8_t *data, size_t len) {
  for (size_t i = 0; i < len; i++) Serial.printf("%02x", data[i]);
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("=== BSV Keygen ===");

  if (!bsv_keys_init()) {
    Serial.println("ERROR: crypto init failed");
    return;
  }

  if (bsv_keys_load()) {
    Serial.println("Existing key loaded from NVS");
  } else {
    Serial.println("Generating new keypair...");
    if (!bsv_keys_generate()) {
      Serial.println("ERROR: key generation failed");
      return;
    }
    bsv_keys_save();
    Serial.println("Key saved to NVS");
  }

  const uint8_t *pub = bsv_keys_get_pubkey();
  Serial.print("PubKey: ");
  printHex(pub, 33);
  Serial.println();

  char addr[36];
  bsv_address_from_pubkey(pub, addr, sizeof(addr));
  Serial.print("Address: ");
  Serial.println(addr);

  Serial.println("=== Done ===");
}

void loop() {
  delay(10000);
}
