#include "FileSystem.hpp"
#include <fstream>
#include <filesystem>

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
            std::filesystem::path workspacePath = std::filesystem::current_path() / "workspace";
            
            if (!std::filesystem::exists(workspacePath)) {
                if (!std::filesystem::create_directories(workspacePath)) {
                    // Fallback to current directory if workspace creation fails
                    return std::filesystem::current_path().string() + "/";
                }
            }

            return workspacePath.string() + "/";
        } catch (const std::exception& e) {
            // Fallback to current directory
            return std::filesystem::current_path().string() + "/";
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

    int readfile(lua_State* L) {
    // Validate input
    if (lua_gettop(L) < 1 || !lua_isstring(L, 1)) {
        luaL_error(L, "readfile: expected string argument");
        return 0;
    }

    const char* path_cstr = lua_tostring(L, 1);
    if (!path_cstr) {
        luaL_error(L, "readfile: invalid path string");
        return 0;
    }

    std::string Path = path_cstr;
    if (Path.empty()) {
        luaL_error(L, "readfile: empty path");
        return 0;
    }

    // Build full path
    std::string FullPath = getWorkspaceFolder() + Path;
    std::replace(FullPath.begin(), FullPath.end(), '\\', '/');

    // Debug output
    printf("[readfile] Attempting to read: %s\n", FullPath.c_str());

    // Check if file exists
    if (!std::filesystem::exists(FullPath)) {
        luaL_error(L, "readfile: file does not exist: %s", FullPath.c_str());
        return 0;
    }

    if (!std::filesystem::is_regular_file(FullPath)) {
        luaL_error(L, "readfile: path is not a regular file: %s", FullPath.c_str());
        return 0;
    }

    // Get file size safely
    std::uintmax_t file_size = 0;
    try {
        file_size = std::filesystem::file_size(FullPath);
    } catch (const std::filesystem::filesystem_error& e) {
        luaL_error(L, "readfile: cannot get file size: %s", e.what());
        return 0;
    }

    printf("[readfile] File size: %lu bytes\n", (unsigned long)file_size);

    // Handle empty file
    if (file_size == 0) {
        lua_pushstring(L, "");
        return 1;
    }

    // Safety check - reasonable file size limit (10MB)
    if (file_size > 10 * 1024 * 1024) {
        luaL_error(L, "readfile: file too large: %lu bytes", (unsigned long)file_size);
        return 0;
    }

    // Open file with extensive error checking
    FILE* file = fopen(FullPath.c_str(), "rb");
    if (!file) {
        luaL_error(L, "readfile: cannot open file: %s (errno: %d)", FullPath.c_str(), errno);
        return 0;
    }

    // Read file content using C-style I/O (more reliable cross-platform)
    char* buffer = nullptr;
    bool success = false;

    try {
        buffer = new char[file_size + 1]; // +1 for null terminator
        if (!buffer) {
            fclose(file);
            luaL_error(L, "readfile: memory allocation failed");
            return 0;
        }

        size_t bytes_read = fread(buffer, 1, file_size, file);
        if (bytes_read != file_size) {
            if (ferror(file)) {
                delete[] buffer;
                fclose(file);
                luaL_error(L, "readfile: read error after %zu bytes", bytes_read);
                return 0;
            }
        }

        buffer[file_size] = '\0'; // Null terminate
        success = true;

    } catch (const std::exception& e) {
        if (buffer) delete[] buffer;
        fclose(file);
        luaL_error(L, "readfile: exception during read: %s", e.what());
        return 0;
    }

    fclose(file);

    if (success) {
        // Push the content to Lua
        lua_pushlstring(L, buffer, file_size);
        delete[] buffer;
        
        printf("[readfile] Successfully read %lu bytes\n", (unsigned long)file_size);
        return 1;
    }

    if (buffer) delete[] buffer;
    luaL_error(L, "readfile: unknown error");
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

    int loadfile(lua_State* L) {
    // Validate input
    if (lua_gettop(L) < 1 || !lua_isstring(L, 1)) {
        luaL_error(L, "loadfile: expected string argument");
        return 0;
    }

    const char* path_cstr = lua_tostring(L, 1);
    if (!path_cstr) {
        luaL_error(L, "loadfile: invalid path string");
        return 0;
    }

    std::string Path = path_cstr;
    if (Path.empty()) {
        luaL_error(L, "loadfile: empty path");
        return 0;
    }

    std::string FullPath = getWorkspaceFolder() + Path;
    std::replace(FullPath.begin(), FullPath.end(), '\\', '/');

    printf("[loadfile] Loading: %s\n", FullPath.c_str());

    // Use readfile to get the content safely
    lua_pushcfunction(L, readfile);
    lua_pushstring(L, Path.c_str());
    
    if (lua_pcall(L, 1, 1, 0) != LUA_OK) {
        // readfile failed, propagate the error
        return 1;
    }

    if (!lua_isstring(L, -1)) {
        luaL_error(L, "loadfile: readfile did not return string");
        return 0;
    }

    // Now we have the file content on stack, call loadstringG
    const char* content = lua_tostring(L, -1);
    if (!content) {
        luaL_error(L, "loadfile: invalid content from readfile");
        return 0;
    }

    // Set chunk name
    std::string chunk_name = "@" + FullPath;
    lua_pushstring(L, chunk_name.c_str());

    // Call loadstringG (content is at -2, chunk name at -1)
    int result = loadstringG(L);
    
    // Clean up the content string from stack
    lua_remove(L, -2 - (result == 2 ? 1 : 0)); // Adjust index based on return count
    
    return result;
}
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