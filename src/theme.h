#ifndef TXTR_THEME_H
#define TXTR_THEME_H

#include <stdio.h>

// RGB values in 0xRRGGBB format. The web terminal shares this palette.
enum {
  THEME_BACKGROUND = 0x000000,
  THEME_TEXT       = 0xf5f5f5,
  THEME_HEADER     = 0x383838,
  THEME_GUTTER     = 0x484848,
  THEME_MUTED      = 0xb4b4b4,
  THEME_ACCENT     = 0x72e6e6,
  THEME_DEBUG      = 0x111417,
  THEME_DEBUG_TEXT = 0xc1cbd2,
};

static inline void set_bg(unsigned rgb) {
  printf("\x1b[48;2;%u;%u;%um", rgb >> 16, (rgb >> 8) & 255, rgb & 255);
}

static inline void set_fg(unsigned rgb) {
  printf("\x1b[38;2;%u;%u;%um", rgb >> 16, (rgb >> 8) & 255, rgb & 255);
}

#endif
