#include <string>
#include "RConsole.hpp"
#include "lstate.h"
#include "lua.h"

namespace ConsoleLib {
    bool   ExistsConsole = false;

    static void SendToAux(const std::string& msg) {
        // Do nothing - no console available
    }

    std::string GetInput() {
        return "";  // Return empty string for Android(win ver aft) 
    }

    void ClearConsole() {
        // Do nothing - no console to clear
    }

    int rconsolecreate(lua_State* L) {
        return 0;  // Just return 0
    }

    int rconsoleclear(lua_State* L) {
        return 0;  // Just return 0
    }

    int rconsoleinput(lua_State* L) {
        lua_pushstring(L, "");  // Push empty string
        return 1;
    }

    int rconsoleprint(lua_State* L) {
        luaL_checktype(L, 1, LUA_TSTRING);
        const char* toprint = lua_tostring(L, 1);

        // mostra aq
        printf("%s", toprint);

        // replica
        //SendToAux(std::string(toprint) + "\n");
        return 0;
    }


    int rconsoledestroy(lua_State* L) {
        return 0;  // Just return 0
    }

    int rconsolesettitle(lua_State* L) {
        return 0;  // Just return 0
    }

    int rconsoletopmost(lua_State* L) {
        return 0;  // Just return 0
    }

    int rconsoleinfo(lua_State* L) {
        return 0;  // Just return 0
    }

    int rconsolewarn(lua_State* L) {
        return 0;  // Just return 0
    }

    int rconsoleerr(lua_State* L) {
        return 0;  // Just return 0
    }

    int rconsolehide(lua_State* L) {
        return 0;  // Just return 0
    }

    int rconsoleshow(lua_State* L) {
        return 0;  // Just return 0
    }

    int rconsoletoggle(lua_State* L) {
        return 0;  // Just return 0
    }

    int rconsolehidden(lua_State* L) {
        lua_pushboolean(L, 0);  // Push false - console is not hidden (doesn't exist)
        return 1;
    }
}

void rconsole_library::initialize(lua_State* L) {
    NewFunction(L, "rconsolecreate", ConsoleLib::rconsolecreate);
    NewFunction(L, "rconsoleclear", ConsoleLib::rconsoleclear);
    NewFunction(L, "rconsoleinput", ConsoleLib::rconsoleinput);
    NewFunction(L, "rconsoleprint", ConsoleLib::rconsoleprint);
    NewFunction(L, "rconsoledestroy", ConsoleLib::rconsoledestroy);
    NewFunction(L, "rconsolesettitle", ConsoleLib::rconsolesettitle);
    NewFunction(L, "rconsoletopmost", ConsoleLib::rconsoletopmost);
    NewFunction(L, "rconsoleinfo", ConsoleLib::rconsoleinfo);
    NewFunction(L, "rconsolewarn", ConsoleLib::rconsolewarn);
    NewFunction(L, "rconsoleerr", ConsoleLib::rconsoleerr);
    NewFunction(L, "rconsolehide", ConsoleLib::rconsolehide);
    NewFunction(L, "rconsoleshow", ConsoleLib::rconsoleshow);
    NewFunction(L, "rconsoletoggle", ConsoleLib::rconsoletoggle);
    NewFunction(L, "rconsolehidden", ConsoleLib::rconsolehidden);
}