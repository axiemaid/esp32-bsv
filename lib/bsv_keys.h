/**
 * bsv_keys.h — BSV secp256k1 key management for ESP32
 *
 * Generates, loads, saves, and exports secp256k1 keypairs using
 * mbedtls (built into ESP32 Arduino core). Keys persist in NVS.
 *
 * Usage:
 *   bsv_keys_init();
 *   if (!bsv_keys_load()) bsv_keys_generate();
 *   bsv_keys_save();
 *   const uint8_t *pub = bsv_keys_get_pubkey();   // 33 bytes compressed
 *   const uint8_t *priv = bsv_keys_get_privkey();  // 32 bytes
 */

#ifndef BSV_KEYS_H
#define BSV_KEYS_H

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <Preferences.h>
#include "mbedtls/ecdsa.h"
#include "mbedtls/ecp.h"
#include "mbedtls/ctr_drbg.h"
#include "mbedtls/entropy.h"

// Internal state — do not access directly
static mbedtls_ecdsa_context _bsv_ec;
static mbedtls_ctr_drbg_context _bsv_rng;
static mbedtls_entropy_context _bsv_entropy;
static uint8_t _bsv_pubkey[33];
static uint8_t _bsv_privkey[32];
static bool _bsv_ready = false;

// NVS namespace and key name
#ifndef BSV_NVS_NAMESPACE
#define BSV_NVS_NAMESPACE "bsv"
#endif
#ifndef BSV_NVS_KEY
#define BSV_NVS_KEY "privkey"
#endif

/**
 * Initialize mbedtls crypto contexts. Call once at startup.
 * Returns true on success.
 */
static inline bool bsv_keys_init() {
  mbedtls_ecdsa_init(&_bsv_ec);
  mbedtls_ctr_drbg_init(&_bsv_rng);
  mbedtls_entropy_init(&_bsv_entropy);

  const char *pers = "bsv_esp32";
  if (mbedtls_ctr_drbg_seed(&_bsv_rng, mbedtls_entropy_func, &_bsv_entropy,
      (const uint8_t *)pers, strlen(pers)) != 0) {
    return false;
  }
  return true;
}

// Internal: derive public key and populate export buffers
static inline bool _bsv_derive_pubkey() {
  // Export compressed public key
  size_t olen;
  uint8_t buf[65];
  if (mbedtls_ecp_point_write_binary(&_bsv_ec.MBEDTLS_PRIVATE(grp),
      &_bsv_ec.MBEDTLS_PRIVATE(Q), MBEDTLS_ECP_PF_COMPRESSED,
      &olen, buf, sizeof(buf)) != 0) return false;
  memcpy(_bsv_pubkey, buf, 33);

  // Export private key
  mbedtls_mpi_write_binary(&_bsv_ec.MBEDTLS_PRIVATE(d), _bsv_privkey, 32);

  _bsv_ready = true;
  return true;
}

/**
 * Generate a new random secp256k1 keypair.
 * Does NOT save to NVS — call bsv_keys_save() after.
 */
static inline bool bsv_keys_generate() {
  if (mbedtls_ecdsa_genkey(&_bsv_ec, MBEDTLS_ECP_DP_SECP256K1,
      mbedtls_ctr_drbg_random, &_bsv_rng) != 0) return false;
  return _bsv_derive_pubkey();
}

/**
 * Load private key from NVS. Recomputes public key.
 * Returns false if no key is stored.
 */
static inline bool bsv_keys_load() {
  Preferences prefs;
  prefs.begin(BSV_NVS_NAMESPACE, true); // read-only
  size_t len = prefs.getBytesLength(BSV_NVS_KEY);
  if (len != 32) { prefs.end(); return false; }

  uint8_t pk[32];
  prefs.getBytes(BSV_NVS_KEY, pk, 32);
  prefs.end();

  if (mbedtls_ecp_group_load(&_bsv_ec.MBEDTLS_PRIVATE(grp), MBEDTLS_ECP_DP_SECP256K1) != 0) return false;
  if (mbedtls_mpi_read_binary(&_bsv_ec.MBEDTLS_PRIVATE(d), pk, 32) != 0) return false;
  if (mbedtls_ecp_mul(&_bsv_ec.MBEDTLS_PRIVATE(grp), &_bsv_ec.MBEDTLS_PRIVATE(Q),
      &_bsv_ec.MBEDTLS_PRIVATE(d), &_bsv_ec.MBEDTLS_PRIVATE(grp).G,
      mbedtls_ctr_drbg_random, &_bsv_rng) != 0) return false;

  return _bsv_derive_pubkey();
}

/**
 * Save current private key to NVS.
 */
static inline bool bsv_keys_save() {
  if (!_bsv_ready) return false;
  Preferences prefs;
  prefs.begin(BSV_NVS_NAMESPACE, false);
  prefs.putBytes(BSV_NVS_KEY, _bsv_privkey, 32);
  prefs.end();
  return true;
}

/** Get compressed public key (33 bytes). NULL if not ready. */
static inline const uint8_t *bsv_keys_get_pubkey() {
  return _bsv_ready ? _bsv_pubkey : NULL;
}

/** Get private key (32 bytes). NULL if not ready. */
static inline const uint8_t *bsv_keys_get_privkey() {
  return _bsv_ready ? _bsv_privkey : NULL;
}

/** Get internal ecdsa context (for bsv_sign). */
static inline mbedtls_ecdsa_context *_bsv_keys_get_ctx() { return &_bsv_ec; }
static inline mbedtls_ctr_drbg_context *_bsv_keys_get_rng() { return &_bsv_rng; }

#endif // BSV_KEYS_H
