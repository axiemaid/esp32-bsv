/**
 * gateway.ino — Serial bridge: receive SIGN commands, sign, return JSON
 *
 * Commands (over serial):
 *   SIGN <hex_sighash_64chars>
 *   PUBKEY
 *   ADDRESS
 */

#include "../../lib/bsv_keys.h"
#include "../../lib/bsv_sign.h"
#include "../../lib/bsv_address.h"

void printHex(const uint8_t *data, size_t len) {
  for (size_t i = 0; i < len; i++) Serial.printf("%02x", data[i]);
}

int parseHex(const char *hex, uint8_t *out, int maxLen) {
  int len = 0;
  while (*hex && *(hex + 1) && len < maxLen) {
    char hi = *hex, lo = *(hex + 1);
    uint8_t b = 0;
    if (hi >= '0' && hi <= '9') b = (hi - '0') << 4;
    else if (hi >= 'a' && hi <= 'f') b = (hi - 'a' + 10) << 4;
    else if (hi >= 'A' && hi <= 'F') b = (hi - 'A' + 10) << 4;
    else break;
    if (lo >= '0' && lo <= '9') b |= (lo - '0');
    else if (lo >= 'a' && lo <= 'f') b |= (lo - 'a' + 10);
    else if (lo >= 'A' && lo <= 'F') b |= (lo - 'A' + 10);
    else break;
    out[len++] = b;
    hex += 2;
  }
  return len;
}

#define BUF_SIZE 256
char buf[BUF_SIZE];
int bufPos = 0;

void processLine(const char *line) {
  if (strncmp(line, "SIGN ", 5) == 0) {
    uint8_t sighash[32];
    if (parseHex(line + 5, sighash, 32) != 32) {
      Serial.println("{\"error\":\"bad_sighash\"}");
      return;
    }
    uint8_t sig[64];
    if (bsv_sign(sighash, sig)) {
      Serial.print("{\"sig\":\"");
      printHex(sig, 64);
      Serial.print("\",\"pubkey\":\"");
      printHex(bsv_keys_get_pubkey(), 33);
      Serial.println("\"}");
    } else {
      Serial.println("{\"error\":\"sign_failed\"}");
    }
  } else if (strcmp(line, "PUBKEY") == 0) {
    Serial.print("{\"pubkey\":\"");
    printHex(bsv_keys_get_pubkey(), 33);
    Serial.println("\"}");
  } else if (strcmp(line, "ADDRESS") == 0) {
    char addr[36];
    bsv_address_from_pubkey(bsv_keys_get_pubkey(), addr, sizeof(addr));
    Serial.print("{\"address\":\"");
    Serial.print(addr);
    Serial.println("\"}");
  } else {
    Serial.println("{\"error\":\"unknown_command\"}");
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  if (!bsv_keys_init()) { Serial.println("{\"error\":\"crypto_init\"}"); return; }
  if (!bsv_keys_load()) {
    bsv_keys_generate();
    bsv_keys_save();
  }

  char addr[36];
  bsv_address_from_pubkey(bsv_keys_get_pubkey(), addr, sizeof(addr));
  Serial.print("{\"ready\":true,\"address\":\"");
  Serial.print(addr);
  Serial.println("\"}");
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (bufPos > 0) {
        buf[bufPos] = '\0';
        processLine(buf);
        bufPos = 0;
      }
    } else if (bufPos < BUF_SIZE - 1) {
      buf[bufPos++] = c;
    }
  }
  delay(1);
}
