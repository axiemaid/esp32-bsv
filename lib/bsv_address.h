/**
 * bsv_address.h — BSV address derivation for ESP32
 *
 * Compressed pubkey → SHA256 → RIPEMD160 → Base58Check address
 * Uses mbedtls for SHA256 and RIPEMD160.
 */

#ifndef BSV_ADDRESS_H
#define BSV_ADDRESS_H

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "mbedtls/sha256.h"
#include "mbedtls/ripemd160.h"

/**
 * Compute pubkey hash: SHA256(pubkey) then RIPEMD160.
 * Input: 33-byte compressed pubkey. Output: 20 bytes.
 */
static inline bool bsv_pubkeyhash(const uint8_t pubkey[33], uint8_t hash_out[20]) {
  uint8_t sha[32];
  mbedtls_sha256(pubkey, 33, sha, 0);
  mbedtls_ripemd160(sha, 32, hash_out);
  return true;
}

// Internal Base58 alphabet
static const char _bsv_b58_alphabet[] = "123456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz";

/**
 * Base58Check encode. Input: data + len. Output: null-terminated string.
 * out must be large enough (len*2 is safe).
 * Returns length of encoded string (excluding null).
 */
static inline int _bsv_base58check_encode(const uint8_t *payload, size_t payload_len, char *out, size_t out_max) {
  // Build: payload + 4-byte checksum
  uint8_t buf[64]; // max payload ~25 bytes for addresses
  if (payload_len > 56) return 0;
  memcpy(buf, payload, payload_len);

  // Double SHA256 for checksum
  uint8_t hash1[32], hash2[32];
  mbedtls_sha256(buf, payload_len, hash1, 0);
  mbedtls_sha256(hash1, 32, hash2, 0);
  memcpy(buf + payload_len, hash2, 4);
  size_t total = payload_len + 4;

  // Count leading zeros
  int zeros = 0;
  for (size_t i = 0; i < total && buf[i] == 0; i++) zeros++;

  // Base58 encode (simple repeated division)
  char tmp[64];
  int tmpLen = 0;

  // Work on a copy
  uint8_t num[64];
  memcpy(num, buf, total);
  size_t numLen = total;

  while (numLen > 0) {
    uint16_t rem = 0;
    size_t newLen = 0;
    for (size_t i = 0; i < numLen; i++) {
      uint16_t acc = rem * 256 + num[i];
      uint8_t q = acc / 58;
      rem = acc % 58;
      if (newLen > 0 || q > 0) {
        num[newLen++] = q;
      }
    }
    tmp[tmpLen++] = _bsv_b58_alphabet[rem];
    numLen = newLen;
  }

  // Add leading '1's for zero bytes
  for (int i = 0; i < zeros; i++) {
    tmp[tmpLen++] = '1';
  }

  // Reverse
  if ((size_t)tmpLen >= out_max) return 0;
  for (int i = 0; i < tmpLen; i++) {
    out[i] = tmp[tmpLen - 1 - i];
  }
  out[tmpLen] = '\0';
  return tmpLen;
}

/**
 * Derive BSV address from compressed public key.
 * Input: 33-byte pubkey. Output: null-terminated Base58Check address.
 * address_out should be at least 35 bytes (34 chars + null).
 * Returns true on success.
 */
static inline bool bsv_address_from_pubkey(const uint8_t pubkey[33], char *address_out, size_t out_max) {
  uint8_t pkh[20];
  bsv_pubkeyhash(pubkey, pkh);

  // Version byte 0x00 (mainnet) + 20-byte hash
  uint8_t payload[21];
  payload[0] = 0x00;
  memcpy(payload + 1, pkh, 20);

  return _bsv_base58check_encode(payload, 21, address_out, out_max) > 0;
}

#endif // BSV_ADDRESS_H
