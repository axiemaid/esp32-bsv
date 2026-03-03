/**
 * bsv_sign.h — ECDSA signing for BSV transactions on ESP32
 *
 * Signs a 32-byte sighash using the loaded secp256k1 private key.
 * Output is raw 64 bytes: r (32) || s (32).
 *
 * NOTE: ESP32 mbedtls does NOT normalize to low-S. The host/gateway
 * must apply low-S normalization before broadcasting to the BSV network.
 *
 * Requires bsv_keys.h to be initialized first.
 */

#ifndef BSV_SIGN_H
#define BSV_SIGN_H

#include <stdint.h>
#include <stdbool.h>
#include "bsv_keys.h"

/**
 * Sign a 32-byte hash. Output: 64 bytes (r || s, 32 each).
 * Returns true on success.
 */
static inline bool bsv_sign(const uint8_t sighash[32], uint8_t sig_out[64]) {
  mbedtls_ecdsa_context *ec = _bsv_keys_get_ctx();
  mbedtls_ctr_drbg_context *rng = _bsv_keys_get_rng();

  mbedtls_mpi r, s;
  mbedtls_mpi_init(&r);
  mbedtls_mpi_init(&s);

  int ret = mbedtls_ecdsa_sign(&ec->MBEDTLS_PRIVATE(grp), &r, &s,
      &ec->MBEDTLS_PRIVATE(d), sighash, 32,
      mbedtls_ctr_drbg_random, rng);

  if (ret == 0) {
    mbedtls_mpi_write_binary(&r, sig_out, 32);
    mbedtls_mpi_write_binary(&s, sig_out + 32, 32);
  }

  mbedtls_mpi_free(&r);
  mbedtls_mpi_free(&s);
  return ret == 0;
}

#endif // BSV_SIGN_H
