#ifndef __SPLIT_LINK_H
#define __SPLIT_LINK_H
#include <stdint.h>

// split65 digital link: the right Black Pill scans its own sensors and the left Black Pill
// reads them over SPI1 (PA5 SCK, PA6 MISO, PA7 MOSI) on cable wires 8, 10, 12.
// Frame: A5 5A seq flags, 48 x uint16 little-endian raw values (ADC lines 2,3,4 x mux 0..15), crc8
#define LINK_MAGIC0 0xA5
#define LINK_MAGIC1 0x5A
#define LINK_LINES 3
#define LINK_MUX 16
#define LINK_HEADER 4
#define LINK_FRAME_LEN (LINK_HEADER + LINK_LINES * LINK_MUX * 2 + 1)
#define LINK_FLAG_HSE_OK 0x01

static inline uint8_t link_crc8(const uint8_t *d, uint16_t n) {
  uint8_t c = 0;
  for (uint16_t i = 0; i < n; i++) {
    c ^= d[i];
    for (int b = 0; b < 8; b++) c = (c & 0x80) ? (uint8_t)((c << 1) ^ 0x07) : (uint8_t)(c << 1);
  }
  return c;
}

static inline void link_pack(uint8_t *f, uint8_t seq, uint8_t flags, const uint16_t v[LINK_LINES][LINK_MUX]) {
  f[0] = LINK_MAGIC0; f[1] = LINK_MAGIC1; f[2] = seq; f[3] = flags;
  uint8_t *p = f + LINK_HEADER;
  for (int a = 0; a < LINK_LINES; a++)
    for (int m = 0; m < LINK_MUX; m++) { *p++ = v[a][m] & 0xFF; *p++ = v[a][m] >> 8; }
  f[LINK_FRAME_LEN - 1] = link_crc8(f, LINK_FRAME_LEN - 1);
}

// returns 1 and fills v if the frame is valid
static inline int link_unpack(const uint8_t *f, uint16_t v[LINK_LINES][LINK_MUX]) {
  if (f[0] != LINK_MAGIC0 || f[1] != LINK_MAGIC1) return 0;
  if (link_crc8(f, LINK_FRAME_LEN - 1) != f[LINK_FRAME_LEN - 1]) return 0;
  const uint8_t *p = f + LINK_HEADER;
  for (int a = 0; a < LINK_LINES; a++)
    for (int m = 0; m < LINK_MUX; m++) { uint16_t x = p[0] | (p[1] << 8); p += 2; if (x > 4095) return 0; v[a][m] = x; }
  return 1;
}
#endif
