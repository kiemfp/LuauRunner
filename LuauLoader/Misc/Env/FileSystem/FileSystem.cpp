#include "FileSystem.hpp"
#include <fstream>
#include <filesystem>
// load file and read file ""fixes"" was AI made (I was really tired, but wanted to finish this, blame me)

// Remove Windows-specific debug output from luau_compileL
inline char* luau_compileL(const char* source, size_t size, lua_CompileOptions* options, size_t* outsize, std::string* ErrMsg)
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

int loadstringG(lua_State* LS) {
    luaL_checktype(LS, 1, LUA_TSTRING);

    size_t sourceLen;
    const char* Source = lua_tolstring(LS, 1, &sourceLen);
    const char* ChunkName = luaL_optstring(LS, 2, "@Spark");

    size_t bytecodeSize;
    std::string compileErrorMessage;
    char* Bytecode = luau_compileL(Source, sourceLen, NULL, &bytecodeSize, &compileErrorMessage);

    if (!Bytecode) {
        lua_pushnil(LS);
        if (!compileErrorMessage.empty()) {
            lua_pushstring(LS, compileErrorMessage.c_str());
        }
        else {
            lua_pushstring(LS, "Failed to compile Luau code.");
        }
        return 2;
    }

    int loadStatus = luau_load(LS, ChunkName, Bytecode, bytecodeSize, LUA_GLOBALSINDEX);

    free(Bytecode);

    if (loadStatus != LUA_OK) {
        lua_pushnil(LS);
        lua_insert(LS, -2);
        return 2;
    }

    return 1;
}


namespace Filesystem {
    // Android-compatible workspace path
std::string getWorkspaceFolder() {
    try {
        // Try to get current path safely
        std::filesystem::path current_path;
        try {
            current_path = std::filesystem::current_path();
        } catch (const std::exception& e) {
            // Fallback for Android
            current_path = "/data/data/com.termux/files/home";
        }
        
        std::filesystem::path workspacePath = current_path / "workspace";
        
        //printf("[getWorkspaceFolder] Current path: %s\n", current_path.string().c_str());
        //printf("[getWorkspaceFolder] Workspace path: %s\n", workspacePath.string().c_str());
        
        if (!std::filesystem::exists(workspacePath)) {
            if (!std::filesystem::create_directories(workspacePath)) {
                printf("[getWorkspaceFolder] Failed to create workspace, using current dir\n");
                return current_path.string() + "/";
            }
        }

        return workspacePath.string() + "/";
    } catch (const std::exception& e) {
        printf("[getWorkspaceFolder] Exception: %s\n", e.what());
        // Ultimate fallback
        return "./";
    }
};

    void _SplitString(std::string Str, std::string By, std::vector<std::string>& Tokens)
    {
        Tokens.push_back(Str);
        const auto splitLen = By.size();
        while (true)
        {
            auto frag = Tokens.back();
            const auto splitAt = frag.find(By);
            if (splitAt == std::string::npos)
                break;
            Tokens.back() = frag.substr(0, splitAt);
            Tokens.push_back(frag.substr(splitAt + splitLen, frag.size() - (splitAt + splitLen)));
        }
    }

    int makefolder(lua_State* L) {
        luaL_checktype(L, 1, LUA_TSTRING);
        std::string Path = luaL_checklstring(L, 1, 0);

        // Use forward slashes for Android
        std::replace(Path.begin(), Path.end(), '\\', '/');
        std::vector<std::string> Tokens;
        _SplitString(Path, "/", Tokens);

        std::string CurrentPath = getWorkspaceFolder();

        for (const auto& Token : Tokens) {
            CurrentPath += Token + "/";

            if (!std::filesystem::is_directory(CurrentPath))
                std::filesystem::create_directory(CurrentPath);
        }

        return 0;
    };

    int isfile(lua_State* L) {
        luaL_checktype(L, 1, LUA_TSTRING);
        std::string Path = luaL_checklstring(L, 1, 0);

        std::string FullPath = getWorkspaceFolder() + Path;
        std::replace(FullPath.begin(), FullPath.end(), '\\', '/');

        lua_pushboolean(L, std::filesystem::exists(FullPath) && std::filesystem::is_regular_file(FullPath));
        return 1;
    };




// Ultra-minimal readfile
int readfile(lua_State* L) {
    const char* path = luaL_checkstring(L, 1);
    std::string FullPath = getWorkspaceFolder() + path;
    
    FILE* file = fopen(FullPath.c_str(), "rb");
    if (!file) {
        luaL_error(L, "cannot open file");
        return 0;
    }
    
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    if (size > 0) {
        char* buffer = new char[size];
        fread(buffer, 1, size, file);
        lua_pushlstring(L, buffer, size);
        delete[] buffer;
    } else {
        lua_pushstring(L, "");
    }
    
    fclose(file);
    return 1;
}
int loadfile(lua_State* L) {
    const char* path = luaL_checkstring(L, 1);
    std::string FullPath = getWorkspaceFolder() + path;
    
    printf("[loadfile DEBUG] Starting for: %s\n", FullPath.c_str());

    // Read file directly
    FILE* file = fopen(FullPath.c_str(), "rb");
    if (!file) {
        luaL_error(L, "cannot open file");
        return 0;
    }
    
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    printf("[loadfile DEBUG] File size: %ld\n", size);
    
    if (size > 0) {
        char* buffer = new char[size + 1];
        fread(buffer, 1, size, file);
        buffer[size] = '\0';
        fclose(file);

        printf("[loadfile DEBUG] Content (first 100 chars): %.100s\n", buffer);
        
        // Push content and chunk name
        lua_pushlstring(L, buffer, size);
        lua_pushstring(L, ("@" + FullPath).c_str());
        
        delete[] buffer;
        
        printf("[loadfile DEBUG] Calling loadstringG, stack top: %d\n", lua_gettop(L));
        
        // Call loadstringG and check what it returns
        int result = loadstringG(L);
        
        printf("[loadfile DEBUG] loadstringG returned: %d\n", result);
        printf("[loadfile DEBUG] Stack top after: %d\n", lua_gettop(L));
        
        if (result == 1) {
            printf("[loadfile DEBUG] Success - function on stack\n");
        } else if (result == 2) {
            printf("[loadfile DEBUG] Error - nil and error message on stack\n");
            if (lua_isstring(L, -1)) {
                printf("[loadfile DEBUG] Error message: %s\n", lua_tostring(L, -1));
            }
        }
        
        return result;
    }
    
    fclose(file);
    luaL_error(L, "empty file");
    return 0;
}


    int writefile(lua_State* L) {
        luaL_checktype(L, 1, LUA_TSTRING);
        luaL_checktype(L, 2, LUA_TSTRING);

        size_t contentSize = 0;
        std::string Path = luaL_checklstring(L, 1, 0);
        const char* Content = luaL_checklstring(L, 2, &contentSize);

        std::replace(Path.begin(), Path.end(), '\\', '/');

        // Android-compatible file extension restrictions
        std::vector<std::string> DisallowedExtensions = {
            ".apk", ".so"  // Android-specific restrictions instead of Windows executables
        };

        for (const std::string& Extension : DisallowedExtensions) {
            if (Path.find(Extension) != std::string::npos) {
                luaL_error(L, "forbidden file extension");
            }
        }

        std::string FullPath = getWorkspaceFolder() + Path;
        std::replace(FullPath.begin(), FullPath.end(), '\\', '/');
        
        // Create parent directories if they don't exist
        std::filesystem::path filePath(FullPath);
        std::filesystem::create_directories(filePath.parent_path());
        
        std::ofstream fileToWrite(FullPath, std::ios::binary);
        if (!fileToWrite.is_open()) {
            luaL_error(L, "Failed to create file: %s", FullPath.c_str());
        }
        
        fileToWrite.write(Content, contentSize);
        fileToWrite.close();

        return 0;
    };

    int listfiles(lua_State* L) {
        luaL_checktype(L, 1, LUA_TSTRING);
        std::string Path = luaL_checklstring(L, 1, 0);

        std::string FullPath = getWorkspaceFolder() + Path;
        std::replace(FullPath.begin(), FullPath.end(), '\\', '/');

        if (!std::filesystem::is_directory(FullPath))
            luaL_error(L, "folder does not exist");

        lua_createtable(L, 0, 0);
        int i = 1;
        for (const auto& entry : std::filesystem::directory_iterator(FullPath)) {
            std::string path = entry.path().filename().string();

            lua_pushinteger(L, i);
            lua_pushstring(L, path.c_str());
            lua_settable(L, -3);
            i++;
        }

        return 1;
    };

    int isfolder(lua_State* L) {
        luaL_checktype(L, 1, LUA_TSTRING);
        std::string Path = luaL_checklstring(L, 1, 0);

        std::string FullPath = getWorkspaceFolder() + Path;
        std::replace(FullPath.begin(), FullPath.end(), '\\', '/');

        lua_pushboolean(L, std::filesystem::is_directory(FullPath));
        return 1;
    };

    int delfolder(lua_State* L) {
        luaL_checktype(L, 1, LUA_TSTRING);
        std::string Path = luaL_checklstring(L, 1, 0);

        std::string FullPath = getWorkspaceFolder() + Path;
        std::replace(FullPath.begin(), FullPath.end(), '\\', '/');

        if (!std::filesystem::remove_all(FullPath))
            luaL_error(L, "folder does not exist");

        return 0;
    };

    int delfile(lua_State* L) {
        luaL_checktype(L, 1, LUA_TSTRING);
        std::string Path = luaL_checklstring(L, 1, 0);

        std::string FullPath = getWorkspaceFolder() + Path;
        std::replace(FullPath.begin(), FullPath.end(), '\\', '/');

        if (!std::filesystem::remove(FullPath))
            luaL_error(L, "file does not exist");

        return 0;
    };

    
    int appendfile(lua_State* L) {
        luaL_checktype(L, 1, LUA_TSTRING);
        luaL_checktype(L, 2, LUA_TSTRING);

        size_t contentSize = 0;
        std::string Path = luaL_checklstring(L, 1, 0);
        const char* Content = luaL_checklstring(L, 2, &contentSize);

        std::replace(Path.begin(), Path.end(), '\\', '/');

        std::string FullPath = getWorkspaceFolder() + Path;
        std::replace(FullPath.begin(), FullPath.end(), '\\', '/');

        // Create parent directories if they don't exist
        std::filesystem::path filePath(FullPath);
        std::filesystem::create_directories(filePath.parent_path());

        std::ofstream fileToWrite(FullPath, std::ios::binary | std::ios::app);
        if (!fileToWrite.is_open()) {
            luaL_error(L, "Failed to open file for appending: %s", FullPath.c_str());
        }
        
        fileToWrite.write(Content, contentSize);
        fileToWrite.close();

        return 0;
    };

    // Simplified for Android - just return the actual file path
    int getcustomasset(lua_State* L) {
        luaL_checktype(L, 1, LUA_TSTRING);
        std::string assetPath = lua_tostring(L, 1);

        std::string fullPathStr = getWorkspaceFolder() + assetPath;
        std::replace(fullPathStr.begin(), fullPathStr.end(), '\\', '/');
        std::filesystem::path FullPath = fullPathStr;

        if (!std::filesystem::is_regular_file(FullPath))
            luaL_error(L, "Failed to find local asset!");

        // Just return the actual file path for Android
        lua_pushlstring(L, fullPathStr.c_str(), fullPathStr.size());
        return 1;
    }
};

void filesystem_library::initialize(lua_State* LS){
    NewFunction(LS, "getcustomasset", Filesystem::getcustomasset);
    NewFunction(LS, "writefile", Filesystem::writefile);
    NewFunction(LS, "readfile", Filesystem::readfile);
    NewFunction(LS, "makefolder", Filesystem::makefolder);
    NewFunction(LS, "isfolder",Filesystem::isfolder);
    NewFunction(LS, "delfile", Filesystem::delfile);
    NewFunction(LS, "appendfile", Filesystem::appendfile);
    NewFunction(LS, "delfolder", Filesystem::delfolder);
    NewFunction(LS, "isfile", Filesystem::isfile);
    NewFunction(LS, "listfiles", Filesystem::listfiles);
    NewFunction(LS, "loadfile", Filesystem::loadfile);
}