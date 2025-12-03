-- File: MainRepo/v2/LuauLoader/workspace/InitScript.luau
-- Luau code credits: kiemfp.

-- [[ CONFIGURATION ]]
local IGNORE_CACHE_BY_DEFAULT = true -- default is true so don't need to reset console to test some script again.
-- [[ CONFIGURATION ]] 

local env, fenv = (getgenv() or _G), getfenv(function() end)
setfenv(1, fenv) -- prevents environment manipulation and then crashing InitScript. Bad but works minimal.

getgenv()._G = getgenv()

getgenv().table = getgenv().table or {}
getgenv().table.keys = newcclosure(function(t) -- todo fix c closure on c side cuz this basically doesn't have a chance to not crash
    -- assert(typeof(t) == "table", "unexpected argument #1 to 'table.keys' (table expected, but got "..typeof(t)..")") -- LUA_TTABLE
    local keys = {}
    local count = 0
    for k, v in pairs(t) do
        count = count + 1
        keys[count] = k
    end
    return keys
end) 

--getgenv().shared = {} -- only exists in Roblox env
-- ^^^^^^^^^^^^^^^ --> decided to add on C side

----- [[Hooks]] -----
--(almost all for android compatibility, since it always have errors like Segmentation Faults)
--(uses hookfunction since you can't really just re-assing it just like "getgenv().loadfile =...")
--(I had enough of programming on C++ on the phone since I had nothing else, then I just decided to do in Lua side)

-- read file hook: prevents seg fault by invalid input, like un-existent file.
getgenv().oldReadFile = hookfunction(readfile, function(path)
    assert(typeof(path) == "string", "invalid argument #1 for readfile (expected string, got \"".. typeof(path).. "\")")
    assert(isfile(path), "file not found: " .. path)
    
    return getgenv().oldReadFile(path)
end)

-- completely removes loadfile, since it is actual ass, doesn't work AT ALL. Always seg faults.
_G.oldLoadFile = hookfunction(loadfile, function(path, chunkname)
    assert(typeof(path) == "string", "invalid argument #1 for loadfile (expected string, got \"".. typeof(path).. "\")")
    assert(isfile(path), "file not found: " .. path)
    
    local content = readfile(path)
    local actual_chunkname = chunkname or ("@" .. path)
    
    return loadstring(content, actual_chunkname)
end)
----- [[Hooks]] -----

--local ChunkName, IgnoreCache = (typeof(ChunkOrIgnoreCache) == "boolean" and nil or ChunkOrIgnoreCache),
--    (typeof(ChunkOrIgnoreCache) == "boolean" and ChunkOrIgnoreCache or (IgnoreCache or false))
getgenv().__modules = {}
getgenv().require = function(ModuleName: string, ChunkOrIgnoreCache, IgnoreCache) -- removed new c closure, since it's causing errors
    assert(typeof(ModuleName) == "string", "bad argument #1 to 'require' (string expected, got " .. typeof(ModuleName) .. ")")
    assert(#ModuleName > 0, "bad argument #1 to 'require' (string cannot be empty)")
    
    -- Check some nasty patterns of args.
    local ChunkName, IgnoreCacheFlag
    
    if ChunkOrIgnoreCache == nil then
        -- Pattern: require(ModuleName)
        ChunkName = nil
        IgnoreCacheFlag = IgnoreCache or IGNORE_CACHE_BY_DEFAULT-- false  -- my personal use case, since I don't want to reopen console ALL THE TIMR
    else
        local secondArgType = typeof(ChunkOrIgnoreCache)
        
        if secondArgType == "string" then
            -- Pattern: require(ModuleName, ChunkName) or require(ModuleName, ChunkName, IgnoreCache)
            ChunkName = ChunkOrIgnoreCache
            
            if IgnoreCache ~= nil then
                assert(typeof(IgnoreCache) == "boolean", "bad argument #3 to 'require' (boolean expected, got " .. typeof(IgnoreCache) .. ")")
            end
            
            IgnoreCacheFlag = IgnoreCache or IGNORE_CACHE_BY_DEFAULT--false -- my personal use case, since I don't want to reopen console ALL THE TIME
            
        elseif secondArgType == "boolean" then
            -- Pattern: require(ModuleName, IgnoreCache)
            ChunkName = nil
            IgnoreCacheFlag = ChunkOrIgnoreCache
            
        else
            error("bad argument #2 to 'require' (string or boolean expected, got " .. secondArgType .. ")")
        end
    end
    
    -- Check Cache first
    if __modules[ModuleName] and not IgnoreCacheFlag then
        return __modules[ModuleName]
    end
    
    -- try different file extensions if not found f firstt
    local pathsToTry = {ModuleName}
    
    if not ModuleName:match("%.luau$") and not ModuleName:match("%.lua$") and not ModuleName:match("%.txt$") then
        table.insert(pathsToTry, ModuleName .. ".luau")
        table.insert(pathsToTry, ModuleName .. ".lua")
        table.insert(pathsToTry, ModuleName .. ".txt")
    end
    
    local foundPath = nil
    local chunk = nil
    
    -- tyr all possible paths TRY
    for _, path in ipairs(pathsToTry) do
        if isfile(path) then
            foundPath = path
            local success, result = pcall(loadfile, path, ChunkName)
            if success then
                chunk = result
                break
            else
                error("Failed to load '" .. path .. "': " .. tostring(result))
            end
        end
    end
    
    if not foundPath then
        error("Module '" .. ModuleName .. "' not found. Tried: " .. table.concat(pathsToTry, ", "))
    end
    
    if not chunk then
        error("Failed to load chunk for '" .. foundPath .. "'")
    end
    
    if not IgnoreCacheFlag then -- I think it's wrong since it's running the chunk? 
        -- Execute the chunk and cache result
        local success, result = pcall(chunk) -- should? 
        if not success then
            error("Error executing module '" .. foundPath .. "': " .. tostring(result))
        end
    
        -- Cache the result
        __modules[ModuleName] = result
        return result
    else
       return result
    end
end
print("Luau Side Environment Loaded, v2.2")
print("Changes: improved InitScript\nCommands: /exit, /clear(plataform dependent)")

print("input your code: ")

while true do
    local UserInput = input("> ")
    if UserInput == "/exit" then break end
    if UserInput == "/clear" then cclear(); continue end
    local success, error = pcall(loadstring(UserInput, "=UserInput")) -- use debug.traceback?
    if not success then
        print("Error: " .. tostring(error))
    end
end