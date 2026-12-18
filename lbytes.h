
#ifndef LBYTES_H_
#define LBYTES_H_

#include <lua/lua.h>
#include <lua/lualib.h>
#include <lua/lauxlib.h>

#include <SDL3/SDL_stdinc.h>

#define LGAME_BYTES_METATABLE "lgame.Bytes"

typedef struct lgame_Bytes {
  uint8_t* data;
  size_t size;
} lgame_Bytes;

lgame_Bytes* lgame_pushbytes(lua_State* L);
lgame_Bytes* lgame_checkbytes(lua_State* L, int idx);
lgame_Bytes* lgame_testbytes(lua_State* L, int idx);

const struct luaL_Reg lgame_bytes_module[];
const struct luaL_Reg lgame_Bytes_methods[];
const struct luaL_Reg lgame_Bytes_metamethods[];

#endif