-- uuid4.lua
local M = {}

local function random_hex(len)
    local chars = "0123456789abcdef"
    local result = ""
    for _ = 1, len do
        local idx = math.random(1, #chars)
        result = result .. chars:sub(idx, idx)
    end
    return result
end

function M.generate()
    local template = "xxxxxxxx-xxxx-4xxx-yxxx-xxxxxxxxxxxx"
    return template:gsub("[xy]", function(c)
        local v = (c == "x") and math.random(0, 15) or math.random(8, 11)
        return string.format("%x", v)
    end)
end

function M.generate_hex()
    return random_hex(32)
end

function M.is_valid(uuid)
    return type(uuid) == "string" 
        and #uuid == 36
        and uuid:match("^%x%x%x%x%x%x%x%x%-%x%x%x%x%-4%x%x%x%-[89ab]%x%x%x%-%x%x%x%x%x%x%x%x%x%x%x%x$") ~= nil
end

return M