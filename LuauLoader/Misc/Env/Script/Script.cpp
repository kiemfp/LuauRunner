#include "Script.hpp"

int gettenv(lua_State* L) {
    luaL_trimstack(L, 1);
    luaL_checktype(L, 1, LUA_TTHREAD);
    lua_State* ls = (lua_State*)lua_topointer(L, 1);
    LuaTable* tab = hvalue(luaA_toobject(ls, LUA_GLOBALSINDEX));

    sethvalue(L, L->top, tab);
    L->top++;

    return 1;
};

int getgenv(lua_State* L) {
    luaL_trimstack(L, 0);
    lua_pushvalue(L, LUA_ENVIRONINDEX);
    return 1;
}


int getgc(lua_State* L) {
    luaL_trimstack(L, 1);
    const bool includeTables = luaL_optboolean(L, 1, false);

    lua_newtable(L);
    lua_newtable(L);

    lua_pushstring(L, "kvs");
    lua_setfield(L, -2, "__mode");

    lua_setmetatable(L, -2);

    typedef struct {
        lua_State* luaThread;
        bool includeTables;
        int itemsFound;
    } GCOContext;

    auto GCContext = GCOContext{ L, includeTables, 0 };

    const auto oldGCThreshold = L->global->GCthreshold;
    L->global->GCthreshold = SIZE_MAX;

    luaM_visitgco(L, &GCContext, [](void* ctx, lua_Page* page, GCObject* gcObj) -> bool {
        const auto context = static_cast<GCOContext*>(ctx);
        const auto luaThread = context->luaThread;

        if (isdead(luaThread->global, gcObj))
            return false;

        const auto gcObjectType = gcObj->gch.tt;
        if (gcObjectType == LUA_TFUNCTION || gcObjectType == LUA_TTHREAD || gcObjectType == LUA_TUSERDATA ||
            gcObjectType == LUA_TLIGHTUSERDATA ||
            gcObjectType == LUA_TBUFFER || gcObjectType == LUA_TTABLE && context->includeTables) {
            luaThread->top->value.gc = gcObj;
            luaThread->top->tt = gcObjectType;
            incr_top(luaThread);

            const auto newTableIndex = context->itemsFound++;
            lua_rawseti(luaThread, -2, newTableIndex);
        }

        return false;
        });

    L->global->GCthreshold = oldGCThreshold;

    return 1;
};

int getreg(lua_State* L) {
    luaL_trimstack(L, 0);

    lua_rawcheckstack(L, 1);
    luaC_threadbarrier(L);

    lua_pushvalue(L, LUA_REGISTRYINDEX);
    return 1;
};


void script_library::initialize(lua_State* L) //commented out's are going to be developed another day. (removed then, too lazy) 
{
    
    NewFunction(L, "gettenv", gettenv);

    NewFunction(L, "getgenv", getgenv);


    NewFunction(L, "getgc", getgc);

    NewFunction(L, "getreg", getreg);
}