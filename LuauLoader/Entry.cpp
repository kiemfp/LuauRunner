//#include <Windows.h>
#include <iostream>
#include <sstream>
#include <fstream>
#include <string>
#include <vector>
#include <filesystem>

#include <cstring>
#include <cstdio>
#include <cstdlib>

#include "Misc/Environment.hpp"
//#include <Misc/JniBridge.hpp> //

#include <Luau/Compiler.h>
#include <Luau/BytecodeBuilder.h>
#include <Luau/BytecodeUtils.h>
#include <Luau/Bytecode.h>
#include <luacode.h>

#include <lapi.h>
#include <lstate.h>
#include <lualib.h>
#include <ldebug.h>
#include <ltable.h>
#include "ldebug.h"
//#include "lapi.h"
#include "lfunc.h"
#include "lmem.h"
#include "lgc.h"
#include "ldo.h"
#include "lbytecode.h"
#include "lua.h"


inline char* luau_compileG(const char* source, size_t size, lua_CompileOptions* options, size_t* outsize, std::string* ErrMsg)
{
    LUAU_ASSERT(outsize);

    Luau::CompileOptions opts;

    if (options)
    {
        static_assert(sizeof(lua_CompileOptions) == sizeof(Luau::CompileOptions), "C and C++ interface must match");
        memcpy(static_cast<void*>(&opts), options, sizeof(opts));
    }

    std::string result = Luau::compile(std::string(source, size), opts);

    if (result.empty())
    {
        if (ErrMsg) {
            *ErrMsg = "Luau compilation failed: invalid syntax or other compilation error (result was empty).";
        }
        *outsize = 0;

        if (ErrMsg) {
            std::cerr << "DEBUG (luau_compileW): Error: '" << *ErrMsg << "'" << std::endl;
        }
        else {
            std::cerr << "DEBUG (luau_compileW): Error Message pointer is null." << std::endl;
        }

        return nullptr;
    }

    char* copy = static_cast<char*>(malloc(result.size()));
    if (!copy) {
        if (ErrMsg) {
            *ErrMsg = "Memory allocation failed for bytecode.";
        }
        *outsize = 0;
        return nullptr;
    }

    memcpy(copy, result.data(), result.size());
    *outsize = result.size();
    return copy;
}


static void replaceString(std::string& source, const std::string_view toReplace, const std::string_view replacement) {
    size_t pos = source.find(toReplace);

    if (pos != std::string::npos) {
        source.replace(pos, toReplace.length(), replacement);
    }
}

void* luau_alloc(void* ud, void* ptr, size_t osize, size_t nsize) {
    (void)ud;
    (void)osize;

    if (nsize == 0) {
        free(ptr);
        return NULL;
    }
    else {
        return realloc(ptr, nsize);
    }
}

int main() {
	std::cout << std::filesystem::current_path().string() << std::endl;
	//system("chcp 65001 > nul"); //utf-8 console
	std::cout << "Starting LuauLoader...\n";
    std::cout << "[Luau]: Made New Lua(u) state!\n";
    lua_State* LS = lua_newstate(luau_alloc, NULL);

    if (!LS) {
        std::cerr << "Failed to create Luau state." << std::endl;
        return 1;
    }
    lua_State* L = lua_newthread(LS); //init script thread. 
    std::cout << "[Luau]: Made InitScript's thread.\n";

    luaL_sandboxthread(L); // safeenv
    std::cout << "[Luau]: SandBoxed InitScript thread(lembra de dar sandbox em todas pelo amor de Deus).\n";

    luaL_openlibs(LS); //open debug, math, os and etc libs. 
    std::cout << "[Luau]: Opened Common Libs(math, os, debug, etc).\n";

    std::cout << "\n[Spark]: Initializing Custom Funcs: \n";
    environment::initialize(LS);// Our Funcs.
    std::cout << "\n[Spark]: Finalized Custom Funcs Initialize! \n";

    std::string Path = std::filesystem::current_path().string();
    
    if (!std::filesystem::exists(Path + "/workspace")) {
        std::filesystem::create_directories(Path + "/workspace");
    }

    size_t bytecodeSize; // to luau load
    std::string CompileErrorMessage; //Auto Explanatory.
    // here: read input
    const std::string scriptPath = std::string(Path) + "/workspace/InitScript.luau"; //ultra lazy method
    std::ifstream file(scriptPath);
    if (!file) {
        std::cerr << "not possible to open " << scriptPath << std::endl;
        lua_close(LS);
        return 1;
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string luauCode = buffer.str();

    if (luauCode.empty()) {
        std::cerr << "InitScript.luau is empty." << std::endl;
        lua_close(LS);
        return 1;
    }

    std::cout << "\n----COMPILING LUAU CODE----" << std::endl;
    //std::cerr << "DEBUG: Luau code received (first 10 chars): " << luauCode.substr(0, std::min((size_t)10, luauCode.length())) << (luauCode.length() > 100 ? "..." : "") << std::endl;

    //luau_compileW is from Env. 
    char* bytecode = luau_compileG(luauCode.c_str(), luauCode.length(), NULL, &bytecodeSize, &CompileErrorMessage);

    if (!bytecode) {
        std::cerr << "Luau compilation of InitScript script failed." << std::endl;
        if (!CompileErrorMessage.empty()) {
            std::cerr << "Compiler error: " << CompileErrorMessage << std::endl;
        }
        else {
            // This block can be redundant if luau_compileW always set ErrMsg (it doesn't?)
            // but it's a really good fallback.
            if (lua_type(L, -1) == LUA_TSTRING) {
                std::cerr << "Error from Lua stack (possibly load/pcall, or idk as didn't call it): " << lua_tostring(L, -1) << std::endl;
                lua_pop(L, 1);
            }
            else {
                std::cerr << "Unknown compilation error for main script (no specific message tho)." << std::endl;
            }
        }
        lua_close(L);
        return 1;
    }
    std::cout << "\n----Compiled Successfully! ----" << std::endl;
    std::cout << "\n----EXECUTING LUAU CODE----" << std::endl;
    int loadStatus = luau_load(L, "@InitScript", bytecode, bytecodeSize, 0);

    free(bytecode);

    if (loadStatus != LUA_OK) {
        std::cerr << "Error loading Luau code: " << lua_tostring(L, -1) << std::endl;
        lua_close(L);
        return 1;
    }

    int pcallStatus = lua_pcall(L, 0, LUA_MULTRET, 0); // :(

    if (pcallStatus != LUA_OK) {
        std::cerr << "Error executing Luau code: " << lua_tostring(L, -1) << std::endl;
    }
	std::cout << L->userdata << std::endl;
    lua_close(L);
    std::cout << "Luau state closed." << std::endl;
    system("pause");
    return 0;
}
