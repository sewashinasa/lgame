

#include <lua/lua.h>
#include <lua/lualib.h>
#include <lua/lauxlib.h>

#include "lcheckfile.h"
#include "lbytes.h"

SDL_IOStream* lgame_checkreadfile(lua_State* L, int fi) {
  SDL_IOStream* io = NULL;
  fi = lua_absindex(L, fi);
  if (lua_type(L, fi) == LUA_TSTRING) {
    const char* filename;
    filename = lua_tostring(L, fi);
    io = SDL_IOFromFile(filename, "rb");
  }
  else if (lua_type(L, fi) == LUA_TUSERDATA) {
    if (luaL_testudata(L, fi, LUA_FILEHANDLE)) {
      luaL_Stream* stream;
      const char* bytes;
      size_t szbytes;
      stream = (luaL_Stream*)luaL_checkudata(L, fi, LUA_FILEHANDLE);
      if (stream->closef == NULL)
        luaL_error(L, "file is closed");
      if (stream->f == NULL)
        luaL_error(L, "incompletely created file");
      lua_getfield(L, fi, "read");
      lua_pushvalue(L, fi);
      lua_pushstring(L, "a");
      if (lua_pcall(L, 2, 1, 0) != LUA_OK)
        luaL_error(L, lua_tostring(L, -1));
      bytes = luaL_checklstring(L, -1, &szbytes);
      io = SDL_IOFromConstMem(bytes, szbytes);
      if (io) {
        lua_pushvalue(L, -1);
        lua_rawsetp(L, LUA_REGISTRYINDEX, io);
      }
      lua_pop(L, 1);
    }
    else if (lgame_testbytes(L, fi)) {
      lgame_Bytes* bytes = lgame_checkbytes(L, fi);
      io = SDL_IOFromConstMem(bytes->data, bytes->size);
      if (io) {
        lua_pushvalue(L, fi);
        lua_rawsetp(L, LUA_REGISTRYINDEX, io);
      }
    }
    else {
      luaL_typeerror(L, fi, "string or FILE* or lgame.Bytes");
    }
  }
  else {
    luaL_typeerror(L, fi, "string or FILE* or lgame.Bytes");
  }
  if (io == NULL)
    luaL_error(L, SDL_GetError());
  return io;
}

bool lgame_closereadfile(lua_State *L, SDL_IOStream *io, int err) {
  if (!io)
    return false;
  lua_pushnil(L);
  lua_rawsetp(L, LUA_REGISTRYINDEX, io);
  bool res = SDL_CloseIO(io);
  if (!res && err)
    return luaL_error(L, SDL_GetError());
  return res;
}

SDL_IOStream* lgame_checkwritefile(lua_State* L, int fi, int *dyn) {
  SDL_IOStream* io = NULL;
  fi = lua_absindex(L, fi);
  if (dyn) *dyn = 0;
  if (lua_type(L, fi) == LUA_TSTRING) {
    const char* filename;
    filename = lua_tostring(L, fi);
    io = SDL_IOFromFile(filename, "wb");
  }
  else if (lua_type(L, fi) == LUA_TUSERDATA) {
    io = SDL_IOFromDynamicMem();
    if (dyn) *dyn = 1;
  }
  else {
    luaL_typeerror(L, fi, "string or FILE*");
  }
  if (io == NULL)
    luaL_error(L, SDL_GetError());
  return io;
}

bool lgame_closewritefile(lua_State *L, SDL_IOStream* io, int fi, int dyn, int err) {
  if (dyn) {
    SDL_PropertiesID prop;
    void* mem;
    size_t memsz;
    fi = lua_absindex(L, fi);
    prop = SDL_GetIOProperties(io);
    if (prop == 0) {
      SDL_CloseIO(io);
      if (err) luaL_error(L, SDL_GetError());
      return false;
    }
    mem = SDL_GetPointerProperty(prop, SDL_PROP_IOSTREAM_DYNAMIC_MEMORY_POINTER, NULL);
    if (mem == NULL) {
      SDL_CloseIO(io);
      if (err) luaL_error(L, SDL_GetError());
      return false;
    }
    memsz = SDL_GetIOSize(io);
    if (memsz < 0) {
      SDL_CloseIO(io);
      if (err) luaL_error(L, SDL_GetError());
      return false;
    }
    lua_getfield(L, fi, "write");
    lua_pushvalue(L, fi);
    lua_pushlstring(L, (const char*)mem, memsz);
    if (lua_pcall(L, 2, 1, 0) != LUA_OK) {
      SDL_CloseIO(io);
      luaL_error(L, lua_tostring(L, -1));
    }
    lua_pop(L, 1);
  }
  SDL_CloseIO(io);
  return true;
}