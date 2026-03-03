/**
 * sign.ino — Load key, wait for hex sighash on serial, sign and print
 */

#include "../../lib/bsv_keys.h"
#include "../../lib/bsv_sign.h"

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

char serialBuf[128];
int serialPos = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);

  if (!bsv_keys_init()) { Serial.println("{\"error\":\"crypto_init\"}"); return; }
  if (!bsv_keys_load()) { Serial.println("{\"error\":\"no_key\"}"); return; }

  Serial.print("{\"ready\":true,\"pubkey\":\"");
  printHex(bsv_keys_get_pubkey(), 33);
  Serial.println("\"}");
  Serial.println("Send 64-char hex sighash to sign:");
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (serialPos > 0) {
        serialBuf[serialPos] = '\0';
        uint8_t sighash[32];
        if (parseHex(serialBuf, sighash, 32) == 32) {
          uint8_t sig[64];
          if (bsv_sign(sighash, sig)) {
            Serial.print("{\"sig\":\"");
            printHex(sig, 64);
            Serial.println("\"}");
          } else {
            Serial.println("{\"error\":\"sign_failed\"}");
          }
        } else {
          Serial.println("{\"error\":\"bad_hex\"}");
        }
        serialPos = 0;
      }
    } else if (serialPos < 127) {
      serialBuf[serialPos++] = c;
    }
  }
  delay(1);
}
