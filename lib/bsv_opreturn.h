/**
 * bsv_opreturn.h — OP_RETURN script builder for ESP32
 *
 * Builds OP_FALSE OP_RETURN scripts with multiple data pushes.
 * Operates on a caller-provided buffer.
 *
 * Usage:
 *   uint8_t script[256];
 *   size_t len = bsv_opreturn_init(script, sizeof(script));
 *   len = bsv_opreturn_push(script, len, sizeof(script), data, data_len);
 *   len = bsv_opreturn_push(script, len, sizeof(script), data2, data2_len);
 *   // script[0..len-1] is the complete scriptPubKey
 */

#ifndef BSV_OPRETURN_H
#define BSV_OPRETURN_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define BSV_OP_FALSE  0x00
#define BSV_OP_RETURN 0x6a

/**
 * Initialize an OP_RETURN script buffer.
 * Writes OP_FALSE OP_RETURN prefix. Returns current length (2).
 * Returns 0 if buffer too small.
 */
static inline size_t bsv_opreturn_init(uint8_t *buf, size_t maxlen) {
  if (maxlen < 2) return 0;
  buf[0] = BSV_OP_FALSE;
  buf[1] = BSV_OP_RETURN;
  return 2;
}

/**
 * Push a data element onto the OP_RETURN script.
 * Handles push opcodes: OP_0 (len=0), direct (1-75), OP_PUSHDATA1, OP_PUSHDATA2.
 * Returns new length, or 0 on overflow.
 */
static inline size_t bsv_opreturn_push(uint8_t *buf, size_t pos, size_t maxlen,
                                         const uint8_t *data, size_t data_len) {
  size_t need;
  if (data_len == 0) {
    need = 1;
  } else if (data_len <= 75) {
    need = 1 + data_len;
  } else if (data_len <= 255) {
    need = 2 + data_len; // OP_PUSHDATA1 + 1-byte len
  } else if (data_len <= 65535) {
    need = 3 + data_len; // OP_PUSHDATA2 + 2-byte len
  } else {
    return 0; // too large
  }

  if (pos + need > maxlen) return 0;

  if (data_len == 0) {
    buf[pos++] = 0x00; // OP_0
  } else if (data_len <= 75) {
    buf[pos++] = (uint8_t)data_len;
    memcpy(buf + pos, data, data_len);
    pos += data_len;
  } else if (data_len <= 255) {
    buf[pos++] = 0x4c; // OP_PUSHDATA1
    buf[pos++] = (uint8_t)data_len;
    memcpy(buf + pos, data, data_len);
    pos += data_len;
  } else {
    buf[pos++] = 0x4d; // OP_PUSHDATA2
    buf[pos++] = (uint8_t)(data_len & 0xFF);
    buf[pos++] = (uint8_t)((data_len >> 8) & 0xFF);
    memcpy(buf + pos, data, data_len);
    pos += data_len;
  }

  return pos;
}

#endif // BSV_OPRETURN_H
