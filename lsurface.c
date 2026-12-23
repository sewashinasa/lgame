
#include <lua/lua.h>
#include <lua/lualib.h>
#include <lua/lauxlib.h>

#include "lsurface.h"
#include "ldisplay.h"
#include "lrect.h"
#include "lcolor.h"
#include "lconsts.h"
#include "lmethod.h"
#include "lcheckfile.h"

#include "pygame/surface.h"

#define MAX(a,b) (((a) > (b)) ? (a) : (b))
#define MIN(a,b) (((a) < (b)) ? (a) : (b))

#define NAMEHINT_SIZE 16
#define NAMEHINT_PNG "PNG"
#define NAMEHINT_BMP "BMP"

static int Surface_new(lua_State* L);
static int Surface_blit(lua_State* L);
static int Surface_fill(lua_State* L);
static int Surface_convert(lua_State* L);
static int Surface_convert_alpha(lua_State* L);
static int Surface_set_colorkey(lua_State* L);
static int Surface_get_colorkey(lua_State* L);
static int Surface_set_alpha(lua_State* L);
static int Surface_get_alpha(lua_State* L);
static int Surface_get_at(lua_State* L);
static int Surface_set_at(lua_State* L);
static int Surface_set_clip(lua_State* L);
static int Surface_get_clip(lua_State* L);
static int Surface_subsurface(lua_State* L);
static int Surface_get_parent(lua_State* L);
static int Surface_get_abs_parent(lua_State* L);
static int Surface_get_offset(lua_State* L);
static int Surface_get_abs_offset(lua_State* L);
static int Surface_get_flags(lua_State* L);
static int Surface_get_size(lua_State* L);
static int Surface_get_width(lua_State* L);
static int Surface_get_height(lua_State* L);
static int Surface_get_bytesize(lua_State* L);
static int Surface_get_bitsize(lua_State* L);
static int Surface_get_masks(lua_State* L);
static int Surface_get_shifts(lua_State* L);
static int Surface__index(lua_State* L);
static int Surface__tostring(lua_State* L);
static int Surface__gc(lua_State* L);

static int surface_load(lua_State* L);
static int surface_save(lua_State* L);

const struct luaL_Reg lgame_surface_module[] = {
  {"load", surface_load},
  {"save", surface_save},
  {"Surface", Surface_new},
  {NULL, NULL}
};

const struct luaL_Reg lgame_Surface_methods[] = {
  {"blit", Surface_blit},
  {"fill", Surface_fill},
  {"convert", Surface_convert},
  {"convert_alpha", Surface_convert_alpha},
  {"set_colorkey", Surface_set_colorkey},
  {"get_colorkey", Surface_get_colorkey},
  {"set_alpha", Surface_set_alpha},
  {"get_alpha", Surface_get_alpha},
  {"get_at", Surface_get_at},
  {"set_at", Surface_set_at},
  {"set_clip", Surface_set_clip},
  {"get_clip", Surface_get_clip},
  {"subsurface", Surface_subsurface},
  {"get_parent", Surface_get_parent},
  {"get_abs_parent", Surface_get_abs_parent},
  {"get_offset", Surface_get_offset},
  {"get_abs_offset", Surface_get_abs_offset},
  {"get_flags", Surface_get_flags},
  {"get_size", Surface_get_size},
  {"get_width", Surface_get_width},
  {"get_height", Surface_get_height},
  {"get_bytesize", Surface_get_bytesize},
  {"get_bitsize", Surface_get_bitsize},
  {"get_masks", Surface_get_masks},
  {"get_shifts",Surface_get_shifts},
  {NULL, NULL}
};

const struct luaL_Reg lgame_Surface_metamethods[] = {
  {"__index", Surface__index},
  {"__tostring", Surface__tostring},
  {"__gc", Surface__gc},
  { NULL, NULL }
};


lgame_Surface* lgame_pushsurface(lua_State* L) {
  lgame_Surface* s;
  s = (lgame_Surface*)lua_newuserdata(L, sizeof(lgame_Surface));
  s->surf = NULL;
  s->isws = 0;
  s->parent = NULL;
  s->parent_ref = LUA_NOREF;
  s->xo = 0;
  s->yo = 0;
  luaL_getmetatable(L, LGAME_SURFACE_METATABLE);
  lua_setmetatable(L, -2);
  return s;
}

lgame_Surface* lgame_checksurface(lua_State* L, int idx) {
  lgame_Surface*s = (lgame_Surface*)luaL_checkudata(L, idx, LGAME_SURFACE_METATABLE);
  if (!s->surf) luaL_error(L, "surface is NULL");
  return s;
}

lgame_Surface* lgame_testsurface(lua_State* L, int idx) {
  return (lgame_Surface*)luaL_testudata(L, idx, LGAME_SURFACE_METATABLE);
}

static int counttruebits(Uint32 Rmask, Uint32 Gmask, Uint32 Bmask, Uint32 Amask) {
  Uint32 masks = Rmask | Gmask | Bmask | Amask;
  int count = 0;
  while (masks) {
    count += (masks & 1);
    masks >>= 1;
  }
  return count;
}

static SDL_PixelFormat dispfmtalpha(void)
{
  SDL_Surface* dispsurf;
  SDL_PixelFormat dispfmt;
  Uint32 dispfmtRmask, dispfmtGmask, dispfmtBmask, dispfmtAmask;
  Uint32 pfe;
  Uint32 Amask = 0xff000000;
  Uint32 Rmask = 0x00ff0000;
  Uint32 Gmask = 0x0000ff00;
  Uint32 Bmask = 0x000000ff;
  int _empty;

  dispsurf = lgame_get_windowsurface();
  if (!dispsurf) {
    SDL_SetError("video mode not set");
    return SDL_PIXELFORMAT_UNKNOWN;
  }

  dispfmt = dispsurf->format;
  SDL_GetMasksForPixelFormat(dispfmt, &_empty, &dispfmtRmask, &dispfmtGmask, &dispfmtBmask, &dispfmtAmask);

  switch (SDL_BYTESPERPIXEL(dispfmt)) {
  case 2:
    /* same behavior as SDL1 */
    if ((dispfmtRmask == 0x1f) &&
      (dispfmtBmask == 0xf800 || dispfmtBmask == 0x7c00)) {
      Rmask = 0xff;
      Bmask = 0xff0000;
    }
    break;
  case 3:
  case 4:
    /* keep the format if the high bits are free */
    if ((dispfmtRmask == 0xff) && (dispfmtBmask == 0xff0000)) {
      Rmask = 0xff;
      Bmask = 0xff0000;
    }
    else if (dispfmtRmask == 0xff00 &&
      (dispfmtBmask == 0xff000000)) {
      Amask = 0x000000ff;
      Rmask = 0x0000ff00;
      Gmask = 0x00ff0000;
      Bmask = 0xff000000;
    }
    break;
  default: /* ARGB8888 */
    break;
  }

  pfe = SDL_GetPixelFormatForMasks(32, Rmask, Gmask, Bmask, Amask);
  if (pfe == SDL_PIXELFORMAT_UNKNOWN) {
    SDL_SetError("unknown pixel format");
    return SDL_PIXELFORMAT_UNKNOWN;
  }

  return pfe;
}

static void cliprect(const SDL_Rect* src, const SDL_Rect* dst, SDL_Rect* res) {
  int x, y, w, h;
  int bottom, right;
  x = MAX(src->x, dst->x);
  y = MAX(src->y, dst->y);
  right = MIN(src->x + src->w, dst->x + dst->w);
  bottom = MIN(src->y + src->h, dst->y + dst->h);
  w = right - x;
  h = bottom - y;
  res->x = 0; res->y = 0; res->w = 0; res->h = 0;
  if (w > 0 && h > 0) {
    res->x = x;
    res->y = y;
    res->w = w;
    res->h = h;
  }
}

static void process_namehint(const char* s, char* buf) {
  int skip = 0;
  for (int i = (int)strlen(s) - 1; i >= 0; i--)
    if (s[i] == '.')
      skip = i;
  SDL_strlcpy(buf, s+skip, NAMEHINT_SIZE);
  for (int i = 0; i < (int)strlen(buf); i++)
    buf[i] = SDL_toupper(buf[i]);
}

static int surface_load(lua_State* L) {
  SDL_IOStream* io = lgame_checkreadfile(L, 1);
  const char* namehint = luaL_optstring(L, 2, NULL);
  SDL_Surface* surface = NULL;
  lgame_Surface* lsurface = NULL;
  if (namehint) {
    char buf[NAMEHINT_SIZE];
    process_namehint(namehint, buf);
    if (!strcmp(buf, NAMEHINT_BMP))
      surface = SDL_LoadBMP_IO(io, false);
    else if (!strcmp(buf, NAMEHINT_PNG))
      surface = SDL_LoadPNG_IO(io, false);
    else {
      lgame_closereadfile(L, io, 0);
      return luaL_error(L, "invalid namehint argument");
    }
  }
  else {
    surface = SDL_LoadSurface_IO(io, false);
  }
  if (!surface) {
    lgame_closereadfile(L, io, 0);
    return luaL_error(L, SDL_GetError());
  }
  lgame_closereadfile(L, io, 1);
  lsurface = lgame_pushsurface(L);
  lsurface->surf = surface;
  return 1;
}

static int surface_save(lua_State* L) {
  int dyn;
  lgame_Surface* surface = lgame_checksurface(L, 1);
  SDL_IOStream* io = lgame_checkwritefile(L, 2, &dyn);
  const char* namehint = luaL_optstring(L, 3, NULL);
  bool res;
  if (namehint) {
    char buf[NAMEHINT_SIZE];
    process_namehint(namehint, buf);
    if (!strcmp(buf, NAMEHINT_BMP))
      res = SDL_SaveBMP_IO(surface->surf, io, false);
    else if (!strcmp(buf, NAMEHINT_PNG))
      res = SDL_SavePNG_IO(surface->surf, io, false);
    else {
      lgame_closewritefile(L, io, 2, dyn, 0);
      return luaL_error(L, "invalid namehint argument");
    }
  }
  else {
    res = SDL_SaveBMP_IO(surface->surf, io, false);
  }
  if (!res) {
    lgame_closewritefile(L, io, 2, dyn, 0);
    return luaL_error(L, SDL_GetError());
  }
  lgame_closewritefile(L, io, 2, dyn, 1);
  return 0;
}

static int Surface_new(lua_State* L) {
  int depth_passed = 0;
  int masks_passed = 0;
  int sw, sh;
  Uint32 flags;
  int depth;
  Uint32 Rmask, Gmask, Bmask, Amask;
  lgame_Surface* self;
  SDL_PixelFormat pf;

  lgame_checkpoint2int(L, 1, &sw, &sh);
  flags = (Uint32)luaL_optinteger(L, 2, 0);
  depth = (int)luaL_optinteger(L, 3, -1);
  if (depth != -1) depth_passed = 1;
  if (!lua_isnoneornil(L, 4)) {
    luaL_checktype(L, 4, LUA_TTABLE); 
    lua_rawgeti(L, 4, 1);
    Rmask = (Uint32)luaL_checkinteger(L, -1);
    lua_pop(L, 1);
    lua_rawgeti(L, 4, 2);
    Gmask = (Uint32)luaL_checkinteger(L, -1);
    lua_pop(L, 1);
    lua_rawgeti(L, 4, 3);
    Bmask = (Uint32)luaL_checkinteger(L, -1);
    lua_pop(L, 1);
    lua_rawgeti(L, 4, 4);
    Amask = (Uint32)luaL_checkinteger(L, -1);
    lua_pop(L, 1);
    masks_passed = 1;
  }

  if (flags & LGAME_SRCALPHA) {
    pf = dispfmtalpha();
  }
  else {
    if (depth_passed && !masks_passed) {
      Rmask = 0; Gmask = 0; Bmask = 0; Amask = 0;
    }
    else if (!depth_passed && masks_passed) {
      depth = counttruebits(Rmask, Gmask, Bmask, Amask);
      if (Rmask == 0xFF000000 && /* RGBX8888 only 32-bit */
          Gmask == 0x00FF0000 &&
          Bmask == 0x0000FF00 &&
          Amask == 0x00000000)
          depth += 8;
      if (Rmask == 0x0000FF00 && /* BGRX8888 only 32-bit */
          Gmask == 0x00FF0000 &&
          Bmask == 0xFF000000 &&
          Amask == 0x00000000)
          depth += 8;
    }
    else if (!depth_passed && !masks_passed) {
      SDL_Surface* sample;
      depth = 32;
      Rmask = 0; 
      Gmask = 0; 
      Bmask = 0; 
      Amask = 0;
      sample = lgame_get_windowsurface();
      if (sample)
        if (!SDL_GetMasksForPixelFormat(sample->format, &depth, &Rmask, &Gmask, &Bmask, &Amask))
          return luaL_error(L, SDL_GetError());
    }
    pf = SDL_GetPixelFormatForMasks(depth, Rmask, Gmask, Bmask, Amask);
  }

  if (pf == 0) return luaL_error(L, SDL_GetError());

  self = lgame_pushsurface(L);
  self->surf = SDL_CreateSurface(sw, sh, pf);
  if (!self->surf) return luaL_error(L, SDL_GetError());

  if (SDL_ISPIXELFORMAT_ALPHA(pf)) {
    if (!SDL_SetSurfaceBlendMode(self->surf, SDL_BLENDMODE_BLEND)) {
      SDL_DestroySurface(self->surf);
      return luaL_error(L, SDL_GetError());
    }
  }

  return 1;
}

static int Surface_blit(lua_State* L) {
  lgame_Surface* self;
  lgame_Surface* src;
  SDL_Surface* _src;
  SDL_Surface* _dst;
  int dstx, dsty;
  SDL_Rect* pdstrect, * psrcrect;
  SDL_Rect dstrect, srcrect;
  self = lgame_checksurface(L, 1); 
  src = lgame_checksurface(L, 2);
  _src = src->surf;
  _dst = self->surf;
  lgame_checkpoint2int(L, 3, &dstx, &dsty);
  dstrect.x = dstx; 
  dstrect.y = dsty;
  dstrect.w = _src->w;
  dstrect.h = _src->h;
  pdstrect = &dstrect;
  if (!lua_isnoneornil(L, 4)) 
    srcrect = lgame_checkrectarg(L, 4);
  else {
    srcrect.x = 0;
    srcrect.y = 0;
    srcrect.w = self->surf->w;
    srcrect.h = self->surf->h;
  }
  psrcrect = &srcrect;
  int blend = (int)luaL_optinteger(L, 5, PYGAME_BLEND_NONE);
  if (blend == PYGAME_BLEND_ALPHA_SDL3) {
    if (!SDL_BlitSurface(_src, psrcrect, _dst, pdstrect)) {
      return luaL_error(L, SDL_GetError());
    }
  }
  else {
    if (pygame_AlphaBlit(_src, psrcrect, _dst, pdstrect, blend) < 0) {
      return luaL_error(L, SDL_GetError());
    }
  }
  cliprect(psrcrect, pdstrect, lgame_pushrect(L));
  return 1;
}

static int Surface_fill(lua_State* L) {
  lgame_Surface* self = lgame_checksurface(L, 1);
  lgame_Color color = lgame_checkcolorarg(L, 2);
  lgame_Rect dst, *pdst = NULL;
  if (!lua_isnoneornil(L, 3))
    dst = lgame_checkrectarg(L, 3);
  else {
    dst.x = 0;
    dst.y = 0;
    dst.w = self->surf->w;
    dst.h = self->surf->h;
  }
  int blend = (int)luaL_optinteger(L, 4, PYGAME_BLEND_NONE);
  pdst = &dst;
  lgame_Rect src, *psrc;
  src.x = 0; 
  src.y = 0; 
  src.w = self->surf->w; 
  src.h = self->surf->h;
  psrc = &src;
  Uint32 p;
  if (SDL_ISPIXELFORMAT_ALPHA(self->surf->format))
    p = SDL_MapSurfaceRGBA(self->surf, color.r, color.g, color.b, color.a);
  else
    p = SDL_MapSurfaceRGB(self->surf, color.r, color.g, color.b);
  if (blend == PYGAME_BLEND_ALPHA_SDL3 || blend == PYGAME_BLEND_NONE) {
    if (!SDL_FillSurfaceRect(self->surf, pdst, p))
      return luaL_error(L, SDL_GetError());
  }
  else {
    if (pygame_FillSurfaceRect(self->surf, pdst, p, blend) < 0)
      return luaL_error(L, SDL_GetError());
  }
  cliprect(psrc, pdst, lgame_pushrect(L));
  return 1;
}

#define CONVERT_FROM_NONE 0x0
#define CONVERT_FROM_DEPTH 0x1
#define CONVERT_FROM_MASKS 0x2
#define CONVERT_FROM_SURFACE 0x3

static int Surface_convert(lua_State* L) {
  lgame_Surface* self;
  lgame_Surface* sample;
  lgame_Surface* conv;
  SDL_Surface* sdlsample;
  int depth;
  Uint32 Rmask, Gmask, Bmask, Amask;
  SDL_PixelFormat cpf;
  int convert_from;
  self = lgame_checksurface(L, 1);
  if (lua_isinteger(L, 2))
    convert_from = CONVERT_FROM_DEPTH;
  else if (lua_istable(L, 2))
    convert_from = CONVERT_FROM_MASKS;
  else if (lua_isuserdata(L, 2))
    convert_from = CONVERT_FROM_SURFACE;
  else if (lua_isnoneornil(L, 2))
    convert_from = CONVERT_FROM_NONE;
  else
    return luaL_typeerror(L, 2, "integer, table, surface or nil");
  switch (convert_from) {
  case (CONVERT_FROM_DEPTH):
    depth = (int)lua_tointeger(L, 2);
    Rmask = 0; Gmask = 0; Bmask = 0; Amask = 0;
    break;
  case (CONVERT_FROM_MASKS):
    lua_rawgeti(L, 2, 1);
    Rmask = (Uint32)luaL_checkinteger(L, -1);
    lua_pop(L, 1);
    lua_rawgeti(L, 2, 2);
    Gmask = (Uint32)luaL_checkinteger(L, -1);
    lua_pop(L, 1);
    lua_rawgeti(L, 2, 3);
    Bmask = (Uint32)luaL_checkinteger(L, -1);
    lua_pop(L, 1);
    lua_rawgeti(L, 2, 4);
    Amask = (Uint32)luaL_checkinteger(L, -1);
    lua_pop(L, 1);
    depth = counttruebits(Rmask, Gmask, Bmask, Amask);
    if (Rmask == 0xFF000000 && /* RGBX8888 only 32-bit */
      Gmask == 0x00FF0000 &&
      Bmask == 0x0000FF00 &&
      Amask == 0x00000000)
      depth += 8;
    if (Rmask == 0x0000FF00 && /* BGRX8888 only 32-bit */
      Gmask == 0x00FF0000 &&
      Bmask == 0xFF000000 &&
      Amask == 0x00000000)
      depth += 8;
    break;
  case (CONVERT_FROM_SURFACE):
    sample = lgame_checksurface(L, 2);
    if (!SDL_GetMasksForPixelFormat(sample->surf->format, &depth, &Rmask, &Gmask, &Bmask, &Amask))
      return luaL_error(L, SDL_GetError());
    break;
  case (CONVERT_FROM_NONE):
    sdlsample = lgame_get_windowsurface();
    if (!sdlsample)
      return luaL_error(L, "video mode not set");
    if (!SDL_GetMasksForPixelFormat(sdlsample->format, &depth, &Rmask, &Gmask, &Bmask, &Amask))
      return luaL_error(L, SDL_GetError());
    break;
  }
  cpf = SDL_GetPixelFormatForMasks(depth, Rmask, Gmask, Bmask, Amask);
  if (!cpf)
    return luaL_error(L, SDL_GetError());
  conv = lgame_pushsurface(L);
  conv->surf = SDL_ConvertSurface(self->surf, cpf);
  if (!conv->surf)
    return luaL_error(L, SDL_GetError());
  return 1;
}

static int Surface_convert_alpha(lua_State* L) {
  lgame_Surface* self;
  lgame_Surface* conv;
  SDL_PixelFormat pfa;
  self = lgame_checksurface(L, 1);
  pfa = dispfmtalpha();
  if (!pfa)
    return luaL_error(L, SDL_GetError());
  conv = lgame_pushsurface(L);
  conv->surf = SDL_ConvertSurface(self->surf, pfa);
  if (!conv->surf)
    return luaL_error(L, SDL_GetError());
  return 1;
}

static int Surface_set_colorkey(lua_State* L) {
  lgame_Surface* self = lgame_checksurface(L, 1);
  lgame_Color* pcolor = NULL;
  if (!lua_isnoneornil(L, 2)) {
    lgame_Color color = lgame_checkcolorarg(L, 2);
    pcolor = &color;
  }
  int flags = (int)luaL_optinteger(L, 3, 0);
  if (pcolor) {
    if (flags & LGAME_RLEACCEL) {
      if (!SDL_SetSurfaceRLE(self->surf, true))
        return luaL_error(L, SDL_GetError());
    }
    else {
      if (!SDL_SetSurfaceRLE(self->surf, false))
        return luaL_error(L, SDL_GetError());
    }
    const SDL_PixelFormatDetails* pfd = SDL_GetPixelFormatDetails(self->surf->format);
    if (pfd == NULL)
      return luaL_error(L, SDL_GetError());
    SDL_Palette* pal = SDL_GetSurfacePalette(self->surf);
    Uint32 key = SDL_MapRGBA(pfd, pal, pcolor->r, pcolor->g, pcolor->b, pcolor->a);
    if (!SDL_SetSurfaceColorKey(self->surf, true, key))
      return luaL_error(L, SDL_GetError());
  }
  else {
    if (SDL_SurfaceHasRLE(self->surf))
      if (!SDL_SetSurfaceRLE(self->surf, false))
        return luaL_error(L, SDL_GetError());
    if (SDL_SurfaceHasColorKey(self->surf))
      if (!SDL_SetSurfaceColorKey(self->surf, false, 0))
        return luaL_error(L, SDL_GetError());
  }
  return 0;
}

static int Surface_get_colorkey(lua_State* L) {
  lgame_Surface* self = lgame_checksurface(L, 1);
  if (SDL_SurfaceHasColorKey(self->surf)) {
    Uint32 key;
    if (!SDL_GetSurfaceColorKey(self->surf, &key))
      return luaL_error(L, SDL_GetError());
    const SDL_PixelFormatDetails* pfd = SDL_GetPixelFormatDetails(self->surf->format);
    if (pfd == NULL)
      return luaL_error(L, SDL_GetError());
    SDL_Palette* pal = SDL_GetSurfacePalette(self->surf);
    Uint8 r, g, b, a;
    SDL_GetRGBA(key, pfd, pal, &r, &g, &b, &a);
    lua_createtable(L, 4, 0);
    lua_pushinteger(L, r);
    lua_rawseti(L, -2, 1);
    lua_pushinteger(L, g);
    lua_rawseti(L, -2, 2);
    lua_pushinteger(L, b);
    lua_rawseti(L, -2, 3);
    lua_pushinteger(L, a);
    lua_rawseti(L, -2, 4);
    return 1;
  }
  lua_pushnil(L);
  return 1;
}

static int Surface_set_alpha(lua_State* L) {
  lgame_Surface* self = lgame_checksurface(L, 1);
  int alpha = (int)luaL_optinteger(L, 2, -1);
  int flags = (int)luaL_optinteger(L, 3, 0);
  if (alpha == -1) {
    if (SDL_SurfaceHasRLE(self->surf))
      if (!SDL_SetSurfaceRLE(self->surf, false))
        return luaL_error(L, SDL_GetError());
    if (!SDL_SetSurfaceBlendMode(self->surf, SDL_BLENDMODE_NONE))
      return luaL_error(L, SDL_GetError());
    alpha = 255;
  }
  SDL_BlendMode blend;
  if (!SDL_GetSurfaceBlendMode(self->surf, &blend)) {
    return luaL_error(L, SDL_GetError());
  }
  if (blend == SDL_BLENDMODE_NONE && !lua_isnoneornil(L, 2)) {
    if (!SDL_SetSurfaceBlendMode(self->surf, SDL_BLENDMODE_BLEND))
      return luaL_error(L, SDL_GetError());
  }
  if (flags & LGAME_RLEACCEL) {
    if (!SDL_SetSurfaceRLE(self->surf, true))
      return luaL_error(L, SDL_GetError());
  }
  else {
    if (!SDL_SetSurfaceRLE(self->surf, false))
      return luaL_error(L, SDL_GetError());
  }
  if (!SDL_SetSurfaceAlphaMod(self->surf, (Uint8)alpha))
    return luaL_error(L, SDL_GetError());
  return 0;
}

static int Surface_get_alpha(lua_State* L) {
  lgame_Surface* self = lgame_checksurface(L, 1);
  Uint8 alpha;
  if (!SDL_GetSurfaceAlphaMod(self->surf, &alpha))
    return luaL_error(L, SDL_GetError());
  lua_pushinteger(L, alpha);
  return 1;
}

static int Surface_get_at(lua_State* L) {
  lgame_Surface* self;
  SDL_Surface* surface;
  const SDL_PixelFormatDetails* pfd;
  SDL_Palette* pal;
  lgame_Color* color;
  int px, py;
  int sw, sh;
  int bpp;
  int pitch;
  void* pixels;
  Uint8* pixel;
  Uint8 rgba[4] = { 0 };
  self = lgame_checksurface(L, 1);
  lgame_checkpoint2intfromargs1(L, &px, &py);
  surface = self->surf;
  sw = surface->w;
  sh = surface->h;
  if ((px < 0 || px >= sw) || (py < 0 || py >= sh))
    return luaL_error(L, "pixel position out of surface area");
  pfd = SDL_GetPixelFormatDetails(surface->format);
  if (SDL_MUSTLOCK(surface))
    if (!SDL_LockSurface(surface))
      return luaL_error(L, SDL_GetError());
  bpp = SDL_BYTESPERPIXEL(surface->format);
  pitch = surface->pitch;
  pixels = surface->pixels;
  pixel = (Uint8*)pixels + (py * pitch) + (px * bpp);
  switch (bpp) {
  case (1):
    pal = SDL_GetSurfacePalette(surface);
    SDL_GetRGBA(*pixel, pfd, pal, &rgba[0], &rgba[1], &rgba[2], &rgba[3]);
    break;
  case (2):
    SDL_GetRGBA(*(Uint16*)pixel, pfd, NULL, &rgba[0], &rgba[1], &rgba[2], &rgba[3]);
    break;
  case (3):
    if (pfd->Rmask == 0xFF0000) {
      rgba[0] = pixel[0];
      rgba[1] = pixel[1];
      rgba[2] = pixel[2];
    }
    else {
      rgba[0] = pixel[2];
      rgba[1] = pixel[1];
      rgba[2] = pixel[0];
    }
    rgba[3] = 255;
    break;
  case (4):
    SDL_GetRGBA(*(Uint32*)pixel, pfd, NULL, &rgba[0], &rgba[1], &rgba[2], &rgba[3]);
    break;
  default:
    if (SDL_MUSTLOCK(surface))
      SDL_UnlockSurface(surface);
    return luaL_error(L, "unknown pixel format");
  }
  if (SDL_MUSTLOCK(surface))
    SDL_UnlockSurface(surface);
  color = lgame_pushcolor(L);
  color->r = rgba[0];
  color->g = rgba[1];
  color->b = rgba[2];
  color->a = rgba[3];
  return 1;
}

static int Surface_set_at(lua_State* L) {
  lgame_Surface* self;
  SDL_Surface* surface;
  const SDL_PixelFormatDetails* pfd;
  SDL_Palette* pal;
  lgame_Color color;
  int px, py;
  int sw, sh;
  int bpp;
  int pitch;
  void* pixels;
  Uint8* pixel;
  self = lgame_checksurface(L, 1);
  lgame_checkpoint2int(L, 2, &px, &py);
  color = lgame_checkcolorarg(L, 3);
  surface = self->surf;
  sw = surface->w;
  sh = surface->h;
  if ((px < 0 || px >= sw) || (py < 0 || py >= sh))
    return luaL_error(L, "pixel position out of surface area");
  pfd = SDL_GetPixelFormatDetails(surface->format);
  if (SDL_MUSTLOCK(surface))
    if (!SDL_LockSurface(surface))
      return luaL_error(L, SDL_GetError());
  bpp = SDL_BYTESPERPIXEL(surface->format);
  pitch = surface->pitch;
  pixels = surface->pixels;
  pixel = (Uint8*)pixels + (py * pitch) + (px * bpp);
  switch (bpp) {
  case (1):
    pal = SDL_GetSurfacePalette(surface);
    *pixel = (Uint8)SDL_MapRGB(pfd, pal, color.r, color.g, color.b);
    break;
  case (2):
    *(Uint16*)pixel = (Uint16)SDL_MapRGBA(pfd, NULL, color.r, color.g, color.b, color.a);
    break;
  case (3):
    if (pfd->Rmask == 0xFF0000) {
      pixel[0] = color.r;
      pixel[1] = color.g;
      pixel[2] = color.b;
    }
    else {
      pixel[0] = color.b;
      pixel[1] = color.g;
      pixel[2] = color.r;
    }
    break;
  case (4):
    *(Uint32*)pixel = (Uint32)SDL_MapRGBA(pfd, NULL, color.r, color.g, color.b, color.a);
    break;
  default:
    if (SDL_MUSTLOCK(surface))
      SDL_UnlockSurface(surface);
    return luaL_error(L, "unknown pixel format");
  }
  if (SDL_MUSTLOCK(surface))
    SDL_UnlockSurface(surface);
  return 0;
}

static int Surface_set_clip(lua_State* L) {
  lgame_Surface* self = lgame_checksurface(L, 1);
  SDL_Rect rect, * prect;
  if (!lua_isnoneornil(L, 2)) {
    rect = lgame_checkrectarg(L, 2);
    prect = &rect;
  }
  else {
    prect = NULL;
  }
  if (!SDL_SetSurfaceClipRect(self->surf, prect))
    return luaL_error(L, SDL_GetError());
  return 0;
}

static int Surface_get_clip(lua_State* L) {
  lgame_Surface* self = lgame_checksurface(L, 1);
  SDL_Rect rect;
  if (!SDL_GetSurfaceClipRect(self->surf, &rect))
    return luaL_error(L, SDL_GetError());
  memcpy(lgame_pushrect(L), &rect, sizeof(rect));
  return 1;
}

static int Surface_subsurface(lua_State* L) {
  lgame_Surface* self;
  lgame_Surface* subsurf;
  lgame_Rect area;
  int subsurf_w, subsurf_h;
  int subsurf_xo, subsurf_yo;
  SDL_PixelFormat subsurf_format;
  Uint8* subsurf_pixels;
  int subsurf_pitch;
  self = lgame_checksurface(L, 1);
  area = lgame_checkrectfromargs1(L);
  subsurf_w = area.w;
  subsurf_h = area.h;
  subsurf_xo = area.x;
  subsurf_yo = area.y;
  if (!(subsurf_xo >= 0 &&
    subsurf_yo >= 0 &&
    subsurf_xo + subsurf_w <= self->surf->w &&
    subsurf_yo + subsurf_h <= self->surf->h))
    return luaL_error(L, "subsurface area out of parent surface area");
  subsurf_format = self->surf->format;
  subsurf_pixels = (Uint8*)self->surf->pixels + (subsurf_yo * self->surf->pitch) + (subsurf_xo * SDL_BYTESPERPIXEL(self->surf->format));
  subsurf_pitch = self->surf->pitch;
  subsurf = lgame_pushsurface(L);
  subsurf->surf = SDL_CreateSurfaceFrom(subsurf_w, subsurf_h, subsurf_format, subsurf_pixels, subsurf_pitch);
  if (subsurf->surf == NULL)
    return luaL_error(L, SDL_GetError());
  lua_pushvalue(L, 1);
  subsurf->parent_ref = luaL_ref(L, LUA_REGISTRYINDEX);
  subsurf->parent = self;
  subsurf->xo = subsurf_xo;
  subsurf->yo = subsurf_yo;
  return 1;
}

static int Surface_get_parent(lua_State* L) {
  lgame_Surface* self = lgame_checksurface(L, 1);
  if (self->parent_ref != LUA_NOREF)
    lua_rawgeti(L, LUA_REGISTRYINDEX, self->parent_ref);
  else
    lua_pushnil(L);
  return 1;
}

static int Surface_get_abs_parent(lua_State* L) {
  lgame_Surface* self = lgame_checksurface(L, 1);
  lgame_Surface* next = self;

  if (!next->parent) {
    lua_pushvalue(L, 1);
    return 1;
  }

  while (1) {
    if (next->parent && !next->parent->parent) {
      break;
    }
    next = next->parent;
  }
  lua_rawgeti(L, LUA_REGISTRYINDEX, next->parent_ref);
  return 1;
}

static int Surface_get_offset(lua_State* L) {
  lgame_Surface* self = lgame_checksurface(L, 1);
  lua_createtable(L, 2, 0);
  lua_pushinteger(L, self->xo);
  lua_rawseti(L, -2, 1);
  lua_pushinteger(L, self->yo);
  lua_rawseti(L, -2, 2);
  return 1;
}

static int Surface_get_abs_offset(lua_State* L) {
  lgame_Surface* self = lgame_checksurface(L, 1);
  lgame_Surface* next = self;
  int xo = 0, yo = 0;
  while (next->parent) {
    xo += next->xo;
    yo += next->yo;
    next = next->parent;
  }
  lua_createtable(L, 2, 0);
  lua_pushinteger(L, xo);
  lua_rawseti(L, -2, 1);
  lua_pushinteger(L, yo);
  lua_rawseti(L, -2, 2);
  return 1;
}

static int Surface_get_flags(lua_State* L) {
  lgame_Surface* self = lgame_checksurface(L, 1);
  Uint32 flags = 0;
  if (SDL_ISPIXELFORMAT_ALPHA(self->surf->format))
    flags |= LGAME_SRCALPHA;
  lua_pushinteger(L, flags);
  return 1;
}

static int Surface_get_size(lua_State* L) {
  lgame_Surface* self = lgame_checksurface(L, 1);
  lgame_pushpoint2int(L, self->surf->w, self->surf->h);
  return 1;
}

static int Surface_get_width(lua_State* L) {
  lgame_Surface* self = lgame_checksurface(L, 1);
  lua_pushinteger(L, self->surf->w);
  return 1;
}

static int Surface_get_height(lua_State* L) {
  lgame_Surface* self = lgame_checksurface(L, 1);
  lua_pushinteger(L, self->surf->h);
  return 1;
}

static int Surface_get_bytesize(lua_State *L) {
  lgame_Surface* self = lgame_checksurface(L, 1);
  lua_pushinteger(L, SDL_BYTESPERPIXEL(self->surf->format));
  return 1;
}

static int Surface_get_bitsize(lua_State* L) {
  lgame_Surface* self = lgame_checksurface(L, 1);
  lua_pushinteger(L, SDL_BITSPERPIXEL(self->surf->format));
  return 1;
}

#define push4ints(L,a,b,c,d)\
  lua_createtable((L), 4, 0);\
  lua_pushinteger((L), (a));\
  lua_rawseti((L), -2, 1);\
  lua_pushinteger((L), (b));\
  lua_rawseti((L), -2, 2);\
  lua_pushinteger((L), (c));\
  lua_rawseti((L), -2, 3);\
  lua_pushinteger((L), (d));\
  lua_rawseti((L), -2, 4);\

static int Surface_get_masks(lua_State* L) {
  Uint32 Rmask, Gmask, Bmask, Amask;
  int _empty;
  lgame_Surface* self = lgame_checksurface(L, 1);
  if (!SDL_GetMasksForPixelFormat(self->surf->format, &_empty, &Rmask, &Gmask, &Bmask, &Amask))
    return luaL_error(L, SDL_GetError());
  push4ints(L, Rmask, Gmask, Bmask, Amask);
  return 1;
}

static int Surface_get_shifts(lua_State* L) {
  lgame_Surface* self = lgame_checksurface(L, 1);
  const SDL_PixelFormatDetails *pfd = SDL_GetPixelFormatDetails(self->surf->format);
  push4ints(L, pfd->Rshift, pfd->Gshift, pfd->Bshift, pfd->Ashift);
  return 1;
}

static int Surface__index(lua_State* L) {
  lgame_Surface* self = lgame_checksurface(L, 1);
  const char* key = luaL_checkstring(L, 2);
  if (strcmp(key, "width") == 0)
    lua_pushinteger(L, self->surf->w);
  else if (strcmp(key, "height") == 0)
    lua_pushinteger(L, self->surf->h);
  else if (strcmp(key, "size") == 0) {
    lua_createtable(L, 2, 0);
    lua_pushinteger(L, self->surf->w);
    lua_rawseti(L, -2, 1);
    lua_pushinteger(L, self->surf->h);
    lua_rawseti(L, -2, 2);
  }
  else if (strcmp(key, "_pixels_address") == 0) {
    lua_pushinteger(L, (intptr_t)self->surf->pixels);
  }
  else {
    lgame_getmethod(L, 1, key);
  }
  return 1;
}

static int Surface__tostring(lua_State* L) {
  lgame_Surface* self = lgame_checksurface(L, 1);
  int sw = self->surf->w;
  int sh = self->surf->h;
  int sbpp = SDL_BITSPERPIXEL(self->surf->format);
  lua_pushfstring(L, "<Surface(%dx%dx%d)>", sw, sh, sbpp);
  return 1;
}

static int Surface__gc(lua_State* L) {
  lgame_Surface* self = lgame_testsurface(L, 1);
  if (self->parent_ref != LUA_NOREF) {
    luaL_unref(L, LUA_REGISTRYINDEX, self->parent_ref);
    self->parent_ref = LUA_NOREF;
  }
  if (self->surf && !self->isws) {
    SDL_DestroySurface(self->surf);
    self->surf = NULL;
  }
  self->parent = NULL;
  return 0;
}