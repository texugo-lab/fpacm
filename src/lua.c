#include "lua.h"

#include <lua5.4/lauxlib.h>
#include <lua5.4/lua.h>
#include <lua5.4/lualib.h>
#include <stdlib.h>
#include <string.h>

#include "../c-string-library/str.h"
#include "../c-vector/vec.h"
#include "essentials.h"

#ifndef FLTCC_VERSION
#define FLTCC_VERSION "0.0.0"
#endif

int versionToInt(string version) {
	string versionCopy = string_create(version);

	int final = 0;
	for (str_size i = 0; i < string_size(versionCopy); i++)
		if (versionCopy[i] == '.') string_remove(versionCopy, i, 1);

	final = atoi(versionCopy);

	string_free(versionCopy);
	return final;
}

string* parseLua() {
	string* args = vector_create();

	lua_State* L = luaL_newstate();
	lua_pushstring(L, FLTCC_VERSION);
	lua_setglobal(L, "FLTCC_VERSION");

	if (luaL_loadfile(L, "fpacm.lua") || lua_pcall(L, 0, 1, 0)) {
		string tmp = string_create("Error with 'fpacm.lua': ");
		string_add(&tmp, lua_tostring(L, -1));
		message(tmp, stderr, MESSAGE_ERROR);
		string_free(tmp);
		lua_close(L);
		exit(1);
	}
	if (lua_isnoneornil(L, -1)) {
		message("Return value not recognized\n", stderr, MESSAGE_ERROR);
		lua_close(L);
		exit(1);
	}

	lua_getfield(L, -1, "args");
	if (strcmp(lua_typename(L, lua_type(L, -1)), "table") != 0) {
		message("'args' is not a table\n", stderr, MESSAGE_ERROR);
		lua_close(L);
		exit(1);
	}

	lua_len(L, -1);
	lua_Integer len = lua_tointeger(L, -1);
	lua_pop(L, 1);

	for (int i = 0; i < len; i++) {
		lua_rawgeti(L, -1, i + 1);
		if (!lua_isstring(L, -1)) {
			string tmp = string_create("Argument args[");
			char   tmp2[4];
			snprintf(tmp2, sizeof(tmp2), "%d", i + 1);
			string_add(&tmp, tmp2);
			string_add(&tmp, "] is not a string\n");
			message(tmp, stderr, MESSAGE_ERROR);
			string_free(tmp);
			lua_close(L);
			exit(1);
		}
		char* arg = (char*)lua_tostring(L, -1);
		lua_pop(L, 1);
		vector_add(&args, arg);
	}
	lua_pop(L, 1);

	lua_getfield(L, -1, "conf");

	if (!lua_isnoneornil(L, -1) && lua_istable(L, -1)) {
		lua_getfield(L, -1, "min_ver");
		if (!lua_isnoneornil(L, -1) && lua_isstring(L, -1)) {
			if (!versionToInt((char*)lua_tostring(L, -1))) {
				message("'min_ver' does not represent an available version\n", stderr, MESSAGE_ERROR);
				lua_close(L);
				exit(1);
			}
			if (versionToInt(FLTCC_VERSION) < versionToInt((char*)lua_tostring(L, -1))) {
				message("FLTCC may be outdated; consider updating it\n", stderr, MESSAGE_ERROR);
				lua_close(L);
				exit(1);
			}
		} else if (!lua_isnoneornil(L, -1) && !lua_isstring(L, -1)) {
			message("'min_ver' is not a string\n", stderr, MESSAGE_ERROR);
			lua_close(L);
			exit(1);
		}
		lua_pop(L, 1);

		lua_getfield(L, -1, "quiet");
		if (!lua_isnoneornil(L, -1) && lua_isstring(L, -1)) {
			if (strcmp(lua_tostring(L, -1), "partial") == 0) vector_add(&args, "-q");
			else if (strcmp(lua_tostring(L, -1), "all") == 0) vector_add(&args, "-Q");
			else if (strcmp(lua_tostring(L, -1), "none") != 0) {
				message("'quiet' is not a valid string(can be [1;32m'all'[0m, [1;33m'partial'[0m, [0mor [1;31m'none'[0m)\n", stderr, MESSAGE_ERROR);
				lua_close(L);
				exit(1);
			}
		} else if (!lua_isnoneornil(L, -1) && !lua_isstring(L, -1)) {
			message("'quiet' is not a string\n", stderr, MESSAGE_ERROR);
			lua_close(L);
			exit(1);
		}
		lua_pop(L, 1);
		lua_getfield(L, -1, "preserve");
		if (!lua_isnoneornil(L, -1) && lua_isboolean(L, -1)) {
			if (lua_toboolean(L, -1)) vector_add(&args, "-p");
		} else if (!lua_isnoneornil(L, -1) && !lua_isboolean(L, -1)) {
			message("'preserve' is not a boolean", stderr, MESSAGE_ERROR);
			lua_close(L);
			exit(1);
		}
	}
	lua_pop(L, 1);

	lua_close(L);

	return args;
}
