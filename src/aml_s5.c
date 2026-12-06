#include "aml_s5.h"
#include "aml.h"

static bool integer(aml_reader_t *r, uint64_t *v) {
  uint8_t op;
  if (!aml_read_u8(r, &op))
    return false;
  switch (op) {
  case 0x00:
    *v = 0;
    return true;
  case 0x01:
    *v = 1;
    return true;
  case 0xFF:
    *v = ~(uint64_t)0;
    return true;
  case 0x0A: {
    uint8_t x;
    if (!aml_read_u8(r, &x))
      return false;
    *v = x;
    return true;
  }
  case 0x0B: {
    uint16_t x;
    if (!aml_read_u16(r, &x))
      return false;
    *v = x;
    return true;
  }
  case 0x0C: {
    uint32_t x;
    if (!aml_read_u32(r, &x))
      return false;
    *v = x;
    return true;
  }
  case 0x0E:
    return aml_read_u64(r, v);
  default:
    return false;
  }
}

static bool candidate(const uint8_t *data, size_t size, size_t start, uint8_t *a, uint8_t *b) {
  aml_reader_t r;
  if (!aml_reader_init(&r, data + start, size - start))
    return false;
  uint8_t op;
  if (!aml_read_u8(&r, &op) || op != 0x08)
    return false;
  if (!aml_peek_u8(&r, &op))
    return false;
  if (op == 0x5C) {
    if (!aml_skip(&r, 1))
      return false;
  }
  if (aml_remaining(&r) < 4)
    return false;
  const uint8_t *n = r.data + r.position;
  if (n[0] != '_' || n[1] != 'S' || n[2] != '5' || n[3] != '_')
    return false;
  if (!aml_skip(&r, 4) || !aml_read_u8(&r, &op) || op != 0x12)
    return false;
  size_t lenpos = r.position;
  uint32_t pkglen;
  if (!aml_read_pkg_length(&r, &pkglen))
    return false;
  size_t lenbytes = r.position - lenpos;
  if (pkglen < lenbytes || pkglen - lenbytes > aml_remaining(&r))
    return false;
  aml_reader_t body;
  if (!aml_reader_init(&body, r.data + r.position, pkglen - lenbytes))
    return false;
  uint8_t count;
  if (!aml_read_u8(&body, &count) || count < 2)
    return false;
  uint64_t x, y;
  if (!integer(&body, &x) || !integer(&body, &y) || x > 7 || y > 7)
    return false;
  *a = (uint8_t)x;
  *b = (uint8_t)y;
  return true;
}

bool aml_find_s5(const uint8_t *aml, size_t length, uint8_t *a, uint8_t *b) {
  if (!aml || !a || !b)
    return false;
  /* A conservative candidate scan, not namespace-aware AML evaluation.
     Never use this as proof that arbitrary firmware is supported. */
  for (size_t i = 0; i < length; ++i)
    if (aml[i] == 0x08 && candidate(aml, length, i, a, b))
      return true;
  return false;
}
