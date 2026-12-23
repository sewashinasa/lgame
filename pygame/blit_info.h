
#ifndef BLIT_INFO_H_
#define BLIT_INFO_H_

#include "surface.h"

/* The structure passed to the low level blit functions */
typedef struct PyGame_BlitInfo {
  int width;
  int height;
  Uint8* s_pixels;
  int s_pxskip;
  int s_skip;
  Uint8* d_pixels;
  int d_pxskip;
  int d_skip;
  const SDL_PixelFormatDetails* src_format;
  const SDL_PixelFormatDetails* dst_format;
  SDL_Palette* src_palette;
  SDL_Palette* dst_palette;
  Uint8 src_blanket_alpha;
  int src_has_colorkey;
  Uint32 src_colorkey;
  SDL_BlendMode src_blend;
  SDL_BlendMode dst_blend;
} PyGame_BlitInfo;

#endif