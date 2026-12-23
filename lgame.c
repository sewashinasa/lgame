
#include <lua/lua.h>
#include <lua/lualib.h>
#include <lua/lauxlib.h>

#include "lbase.h"
#include "lrect.h"
#include "lcolor.h"
#include "lsurface.h"
#include "ldisplay.h"
#include "levent.h"
#include "lmouse.h"
#include "lkey.h"
#include "ltransform.h"
#include "ltime.h"
#include "lbytes.h"
#include "lfilesystem.h"
#include "limage.h"
#include "lmixer.h"
#include "lfont.h"
#include "lmusic.h"
#include "lconsts.h"
#include "lmethod.h"

static void createmetatable(lua_State* L, 
  const char* name, 
  const struct luaL_Reg* methods, 
  const struct luaL_Reg* metamethods) {
  luaL_newmetatable(L, name);
  if (metamethods) 
    luaL_setfuncs(L, metamethods, 0);
  if (methods) {
    lua_newtable(L);
    luaL_setfuncs(L, methods, 0);
    lua_setfield(L, -2, LGAME_METHODS);
  }
}

static void createmodule(lua_State* L,
  const char* name,
  const struct luaL_Reg* module) {
  lua_newtable(L);
  luaL_setfuncs(L, module, 0);
  lua_setfield(L, -2, name);
}

static void createsubmodule(lua_State* L, 
  const char* parent, 
  const char* child, 
  const struct luaL_Reg* module) {
  lua_getfield(L, -1, parent);
  lua_newtable(L);
  luaL_setfuncs(L, module, 0);
  lua_setfield(L, -2, child);
  lua_pop(L, 1);
}

static void pushfunction(lua_State* L, const char* n, lua_CFunction f) {
  lua_pushcfunction(L, f);
  lua_setfield(L, -2, n);
}

static lua_CFunction getfunction(lua_State* L, const char* n, const struct luaL_Reg *r) {
  const struct luaL_Reg* pr = r;
  while (pr->name) {
    if (strcmp(pr->name, n) == 0) {
      return pr->func;
    }
    pr++;
  }
  return NULL;
}

__declspec(dllexport) int luaopen_lgame(lua_State* L) {
  createmetatable(L, LGAME_RECT_METATABLE, lgame_Rect_methods, lgame_Rect_metamethods);
  createmetatable(L, LGAME_COLOR_METATABLE, lgame_Color_methods, lgame_Color_metamethods);
  createmetatable(L, LGAME_SURFACE_METATABLE, lgame_Surface_methods, lgame_Surface_metamethods);
  createmetatable(L, LGAME_EVENT_METATABLE, lgame_Event_methods, lgame_Event_metamethods);
  createmetatable(L, LGAME_SCANCODEWRAPPER_METATABLE, NULL, lgame_ScancodeWrapper_methods);
  createmetatable(L, LGAME_CLOCK_METATABLE, lgame_Clock_methods, lgame_Clock_metamethods);
  createmetatable(L, LGAME_VIDEOINFO_METATABLE, NULL, lgame_VideoInfo_metamethods);
  createmetatable(L, LGAME_BYTES_METATABLE, lgame_Bytes_methods, lgame_Bytes_metamethods);
  createmetatable(L, LGAME_SOUND_METATABLE, lgame_Sound_methods, lgame_Sound_metamethods);
  createmetatable(L, LGAME_CHANNEL_METATABLE, lgame_Channel_methods, lgame_Channel_metamethods);
  createmetatable(L, LGAME_FONT_METATABLE, lgame_Font_methods, lgame_Font_metamethods);

  lua_newtable(L);
  
  luaL_newmetatable(L, "LGAME_METATABLE");
  lua_pushcfunction(L, getfunction(L, "quit", lgame_base_module));
  lua_setfield(L, -2, "__gc");
  lua_setmetatable(L, -2);

  createmodule(L, "rect", lgame_rect_module);
  createmodule(L, "color", lgame_color_module);
  createmodule(L, "surface", lgame_surface_module);
  createmodule(L, "display", lgame_display_module);
  createmodule(L, "event", lgame_event_module);
  createmodule(L, "mouse", lgame_mouse_module);
  createmodule(L, "key", lgame_key_module);
  createmodule(L, "transform", lgame_transform_module);
  createmodule(L, "time", lgame_time_module);
  createmodule(L, "bytes", lgame_bytes_module);
  createmodule(L, "filesystem", lgame_filesystem_module);
  createmodule(L, "image", lgame_image_module);
  createmodule(L, "font", lgame_font_module);
  createmodule(L, "mixer", lgame_mixer_module);
  createsubmodule(L, "mixer", "music", lgame_music_module);

  pushfunction(L, "init", getfunction(L, "init", lgame_base_module));
  pushfunction(L, "quit", getfunction(L, "quit", lgame_base_module));
  pushfunction(L, "get_init", getfunction(L, "get_init", lgame_base_module));
  pushfunction(L, "type", getfunction(L, "type", lgame_base_module));

  pushfunction(L, "Rect", getfunction(L, "Rect", lgame_rect_module));
  pushfunction(L, "Color", getfunction(L, "Color", lgame_color_module));
  pushfunction(L, "Surface", getfunction(L, "Surface", lgame_surface_module));

  LGAMECONSTS_DEFINESURFACE(L);
  LGAMECONSTS_DEFINEBLENDMODE(L);
  LGAMECONSTS_DEFINEEVENTS(L);
  LGAMECONSTS_DEFINEKEYS(L);
  LGAMECONSTS_DEFINEMODS(L);
  LGAMECONSTS_DEFINEDISPLAY(L);
  LGAMECONSTS_DEFINEFONTDIRS(L);

  return 1;
}