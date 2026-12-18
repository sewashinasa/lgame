
#include <lua/lua.h>
#include <lua/lualib.h>
#include <lua/lauxlib.h>

#include "lbytes.h"
#include "lmethod.h"

static int Bytes_new(lua_State* L);
static int Bytes_set_byte(lua_State* L);
static int Bytes_get_byte(lua_State* L);
static int Bytes_get_size(lua_State* L);
static int Bytes__tostring(lua_State* L);
static int Bytes__index(lua_State* L);
static int Bytes__gc(lua_State* L);

const struct luaL_Reg lgame_bytes_module[] = {
  { "Bytes", Bytes_new },
  { NULL, NULL }
};

const struct luaL_Reg lgame_Bytes_methods[] = {
  { "set_byte", Bytes_set_byte },
  { "get_byte", Bytes_get_byte },
  { "get_size", Bytes_get_size },
  { NULL, NULL }
};

const struct luaL_Reg lgame_Bytes_metamethods[] = {
  { "__tostring", Bytes__tostring },
  { "__index", Bytes__index },
  { "__gc", Bytes__gc },
  { NULL, NULL }
};

lgame_Bytes* lgame_pushbytes(lua_State* L) {
  lgame_Bytes* bytes = (lgame_Bytes*)lua_newuserdata(L, sizeof(lgame_Bytes));
  bytes->data = NULL;
  bytes->size = 0;
  luaL_getmetatable(L, LGAME_BYTES_METATABLE);
  lua_setmetatable(L, -2);
  return bytes;
}

lgame_Bytes* lgame_checkbytes(lua_State* L, int idx) {
  return (lgame_Bytes*)luaL_checkudata(L, idx, LGAME_BYTES_METATABLE);
}

lgame_Bytes* lgame_testbytes(lua_State* L, int idx) {
  return (lgame_Bytes*)luaL_testudata(L, idx, LGAME_BYTES_METATABLE);
}

static int Bytes_new(lua_State* L) {
  size_t bl;
  const char* bytes = luaL_checklstring(L, 1, &bl);
  lgame_Bytes* self = lgame_pushbytes(L);
  self->data = (uint8_t*)SDL_malloc(bl);
  if (!self->data) {
    return luaL_error(L, "out of memory");
  }
  self->size = bl;
  SDL_memcpy(self->data, bytes, bl);
  return 1;
}

static int Bytes_set_byte(lua_State* L) {
  lgame_Bytes* self = lgame_checkbytes(L, 1);
  size_t index = (size_t)luaL_checkinteger(L, 2);
  lua_Integer value = (lua_Integer)luaL_checkinteger(L, 3);
  if (index < 1 || index > self->size) {
    return luaL_error(L, "index out of bounds");
  }
  if (value < 0 || value > 255) {
    return luaL_error(L, "value must be between 0 and 255");
  }
  self->data[index - 1] = (uint8_t)value;
  return 0;
}

static int Bytes_get_byte(lua_State* L) {
  lgame_Bytes* self = lgame_checkbytes(L, 1);
  size_t index = (size_t)luaL_checkinteger(L, 2);
  if (index < 1 || index > self->size) {
    return luaL_error(L, "index out of bounds");
  }
  lua_pushinteger(L, (lua_Integer)self->data[index - 1]);
  return 1;
}

static int Bytes_get_size(lua_State* L) {
  lua_pushinteger(L, (lua_Integer)lgame_checkbytes(L, 1)->size);
  return 1;
}

static int Bytes__tostring(lua_State* L) {
  lgame_Bytes* self = lgame_checkbytes(L, 1);
  char buffer[256];
  snprintf(buffer, 256, "<Bytes(data = %p, size = %llu)>", self->data, self->size);
  lua_pushstring(L, buffer);
  return 1;
}

static int Bytes__index(lua_State* L) {
  lgame_Bytes* self = lgame_checkbytes(L, 1);
  const char* key = luaL_checkstring(L, 2);
  lgame_getmethod(L, 1, key);
  return 1;
}

static int Bytes__gc(lua_State* L) {
  lgame_Bytes* self = lgame_checkbytes(L, 1);
  if (self->data) {
    SDL_free(self->data);
    self->data = NULL;
  }
  self->size = 0;
  return 0;
}
