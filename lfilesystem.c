
#include <lua/lua.h>
#include <lua/lualib.h>
#include <lua/lauxlib.h>

#include <SDL3/SDL_filesystem.h>

static int filesystem_copy(lua_State* L);
static int filesystem_mkdir(lua_State* L);
static int filesystem_listdir(lua_State* L);
static int filesystem_get_base_path(lua_State* L);
static int filesystem_get_pref_path(lua_State* L);
static int filesystem_get_cwd(lua_State* L);
static int filesystem_exists(lua_State* L);
static int filesystem_type(lua_State* L);
static int filesystem_remove(lua_State* L);
static int filesystem_rename(lua_State* L);

const struct luaL_Reg lgame_filesystem_module[] = {
  { "copy", filesystem_copy },
  { "mkdir", filesystem_mkdir },
  { "listdir", filesystem_listdir },
  { "get_base_path", filesystem_get_base_path },
  { "get_pref_path", filesystem_get_pref_path },
  { "get_cwd", filesystem_get_cwd },
  { "exists", filesystem_exists },
  { "type", filesystem_type },
  { "remove", filesystem_remove },
  { "rename", filesystem_rename },
  { NULL, NULL }
};

static int filesystem_copy(lua_State* L) {
  const char* old = luaL_checkstring(L, 1);
  const char* new = luaL_checkstring(L, 2);

  if (!SDL_CopyFile(old, new))
    return luaL_error(L, SDL_GetError());

  return 0;
}

static int filesystem_mkdir(lua_State* L) {
  const char* path = luaL_checkstring(L, 1);
  
  if (!SDL_CreateDirectory(path))
    return luaL_error(L, SDL_GetError());

  return 0;
}

static SDL_EnumerationResult EnumerateDirectoryCallback(void* userdata, const char* direname, const char* fname) {
  (void)fname;
  lua_State* L = (lua_State*)userdata;
  lua_pushstring(L, fname);
  lua_rawseti(L, -2, lua_rawlen(L, -2) + 1);
  return SDL_ENUM_CONTINUE;
}

static int filesystem_listdir(lua_State* L) {
  const char* path = luaL_checkstring(L, 1);

  lua_newtable(L);
  SDL_EnumerateDirectory(path, EnumerateDirectoryCallback, L);

  return 1;
}

static int filesystem_get_base_path(lua_State* L) {
  const char* base = SDL_GetBasePath();
  if (!base)
    return luaL_error(L, SDL_GetError());

  lua_pushstring(L, base);
  return 1;
}

static int filesystem_get_pref_path(lua_State* L) {
  const char* org = luaL_checkstring(L, 1);
  const char* app = luaL_checkstring(L, 2);

  char* pref = SDL_GetPrefPath(org, app);
  if (!pref)
    return luaL_error(L, SDL_GetError());

  lua_pushstring(L, pref);
  SDL_free(pref);

  return 1;
}

static int filesystem_get_cwd(lua_State* L) {
  char* dir = SDL_GetCurrentDirectory();
  if (!dir)
    return luaL_error(L, SDL_GetError());

  lua_pushstring(L, dir);
  SDL_free(dir);

  return 1;
}

static int filesystem_exists(lua_State* L) {
  const char* path = luaL_checkstring(L, 1);
  lua_pushboolean(L, SDL_GetPathInfo(path, NULL));
  return 1;
}

static int filesystem_type(lua_State* L) {
  const char* path = luaL_checkstring(L, 1);

  SDL_PathInfo pinfo;
  SDL_zero(pinfo);
  if (!SDL_GetPathInfo(path, &pinfo))
    return luaL_error(L, SDL_GetError());

  switch (pinfo.type) {
  case (SDL_PATHTYPE_FILE):
    lua_pushstring(L, "file");
    break;
  case (SDL_PATHTYPE_DIRECTORY):
    lua_pushstring(L, "directory");
    break;
  default: /* case (SDL_PATHTYPE_OTHER): */
    lua_pushstring(L, "other");
    break;
  }

  return 1;
}

static int filesystem_remove(lua_State* L) {
  const char* path = luaL_checkstring(L, 1);

  if (!SDL_RemovePath(path))
    return luaL_error(L, SDL_GetError());

  return 0;
}

static int filesystem_rename(lua_State* L) {
  const char* old = luaL_checkstring(L, 1);
  const char* new = luaL_checkstring(L, 2);

  if (!SDL_RenamePath(old, new))
    return luaL_error(L, SDL_GetError());

  return 0;
}