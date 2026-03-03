# esp32-bsv

Bare-bones BSV cryptographic primitives for ESP32 microcontrollers. No WiFi needed for crypto operations — just mbedtls (built into every ESP32).

## What this is

A minimal, header-only C library that gives any ESP32:
- **secp256k1 keypair generation** with NVS persistence
- **ECDSA transaction signing** (raw 64-byte r||s output)
- **BSV address derivation** (Base58Check)
- **OP_RETURN script building** for data transactions

Extracted and cleaned up from the [spatial-protocol](https://github.com/pafend/spatial-protocol) firmware.

## Hardware

Any ESP32 board with mbedtls support (virtually all of them):
- ESP32-WROOM
- ESP32-S3
- ESP32-C3
- etc.

## Dependencies

- **Arduino ESP32 core** (2.x or 3.x)
- **mbedtls** — built-in, no extra installs

## Repo structure

```
esp32-bsv/
├── lib/
│   ├── bsv_keys.h        # Key management (generate/load/save/export)
│   ├── bsv_sign.h         # ECDSA signing
│   ├── bsv_address.h      # Address derivation (pubkeyhash + Base58Check)
│   └── bsv_opreturn.h     # OP_RETURN script builder
├── examples/
│   ├── keygen/keygen.ino   # Generate keypair, print address
│   ├── sign/sign.ino       # Interactive sighash signing via serial
│   ├── beacon/beacon.ino   # Broadcast pubkey over ESP-NOW
│   └── gateway/gateway.ino # Serial command bridge (SIGN/PUBKEY/ADDRESS)
├── tools/
│   └── gateway.cjs         # Node.js serial bridge + WoC broadcast
├── .gitignore
└── README.md
```

## Quick start

1. Open `examples/keygen/keygen.ino` in Arduino IDE
2. Select your ESP32 board
3. Flash and open Serial Monitor (115200 baud)
4. You'll see your BSV address:

```
=== BSV Keygen ===
Generating new keypair...
Key saved to NVS
PubKey: 02a1b2c3...
Address: 1A1zP1eP5QGefi2DMPTfTL5SLmv7DivfNa
=== Done ===
```

The key persists across reboots and reflashes (stored in NVS flash).

## API Reference

### bsv_keys.h

```c
bool bsv_keys_init();                          // Init crypto contexts
bool bsv_keys_generate();                      // Generate new keypair
bool bsv_keys_load();                          // Load from NVS (false if none)
bool bsv_keys_save();                          // Save to NVS
const uint8_t *bsv_keys_get_pubkey();          // 33 bytes compressed, or NULL
const uint8_t *bsv_keys_get_privkey();         // 32 bytes, or NULL
```

Configure NVS namespace/key before including:
```c
#define BSV_NVS_NAMESPACE "myapp"
#define BSV_NVS_KEY "key"
#include "bsv_keys.h"
```

### bsv_sign.h

```c
bool bsv_sign(const uint8_t sighash[32], uint8_t sig_out[64]);
```

Signs a 32-byte hash. Output is raw `r || s` (32 bytes each).

### bsv_address.h

```c
bool bsv_pubkeyhash(const uint8_t pubkey[33], uint8_t hash_out[20]);
bool bsv_address_from_pubkey(const uint8_t pubkey[33], char *address_out, size_t out_max);
```

### bsv_opreturn.h

```c
size_t bsv_opreturn_init(uint8_t *buf, size_t maxlen);
size_t bsv_opreturn_push(uint8_t *buf, size_t pos, size_t maxlen, const uint8_t *data, size_t data_len);
```

Example:
```c
uint8_t script[256];
size_t len = bsv_opreturn_init(script, sizeof(script));
len = bsv_opreturn_push(script, len, sizeof(script), (uint8_t*)"hello", 5);
len = bsv_opreturn_push(script, len, sizeof(script), (uint8_t*)"world", 5);
// script[0..len-1] = OP_FALSE OP_RETURN <"hello"> <"world">
```

## Low-S normalization

⚠️ **Important:** ESP32's mbedtls ECDSA produces raw signatures that may have high-S values. The BSV network requires low-S signatures ([BIP 62](https://github.com/bitcoin/bips/blob/master/bip-0062.mediawiki)).

The ESP32 signs raw — your gateway/host must normalize S before broadcast:

```javascript
// In your gateway code:
const N = BigInt('0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEBAAEDCE6AF48A03BBFD25E8CD0364141');
let s = BigInt('0x' + sigHex.slice(64));
if (s > N / 2n) s = N - s;
```

This is intentionally left to the host side to keep the ESP32 library minimal.

## See also

- [spatial-protocol](https://github.com/pafend/spatial-protocol) — real-world usage of this library for mesh-based spatial proofs on BSV
