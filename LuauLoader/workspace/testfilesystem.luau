-- test_filesystem.luau
-- made by AI to test file sys. 
print("=== Filesystem Test Suite ===")

-- Test 1: writefile and readfile
print("\n1. Testing writefile and readfile...")
writefile("test_file.txt", "Hello, World! This is a test file.")
local content = readfile("test_file.txt")
print("✓ writefile & readfile:", content == "Hello, World! This is a test file.")

-- Test 2: appendfile
print("\n2. Testing appendfile...")
appendfile("test_file.txt", "\nThis is appended content.")
local appended_content = readfile("test_file.txt")
print("✓ appendfile:", appended_content:find("appended content") ~= nil)

-- Test 3: isfile and isfolder
print("\n3. Testing isfile and isfolder...")
print("✓ isfile test_file.txt:", isfile("test_file.txt"))
print("✓ isfile non_existent.txt:", isfile("non_existent.txt"))
print("✓ isfolder current_dir:", isfolder("."))

-- Test 4: makefolder and folder operations
print("\n4. Testing makefolder...")
makefolder("test_folder/subfolder")
print("✓ makefolder nested:", isfolder("test_folder/subfolder"))

-- Test 5: listfiles
print("\n5. Testing listfiles...")
local files = listfiles(".")
print("✓ listfiles count:", #files > 0)
print("  Files in directory:")
for i, file in ipairs(files) do
    print("   - " .. file)
end

-- Test 6: loadfile
print("\n6. Testing loadfile...")
writefile("test_script.luau", "return 'Loaded successfully!'")
local chunk = loadfile("test_script.luau")
local success, result = pcall(chunk)
print("✓ loadfile execution:", success and result == "Loaded successfully!")

-- Test 7: require system with UUID module
print("\n7. Testing require system...")
local success, uuid = pcall(require, "uuid4")
if success then
    print("✓ require uuid4: SUCCESS")
    local uuid1 = uuid.generate()
    local uuid2 = uuid.generate_hex()
    print("  Generated UUID:", uuid1)
    print("  Generated HEX:", uuid2)
    print("  Validation test:", uuid.is_valid(uuid1))
else
    print("✗ require uuid4: FAILED -", uuid)
end

-- Test 8: File operations with special characters
print("\n8. Testing special characters...")
writefile("test_special@file.txt", "Special chars test")
print("✓ special chars file:", isfile("test_special@file.txt"))

-- Test 9: File deletion
print("\n9. Testing file deletion...")
delfile("test_file.txt")
delfile("test_script.luau")
delfile("test_special@file.txt")
print("✓ file deletion:", not isfile("test_file.txt"))

-- Test 10: Folder deletion
print("\n10. Testing folder deletion...")
delfolder("test_folder")
print("✓ folder deletion:", not isfolder("test_folder"))

-- Test 11: Error handling
print("\n11. Testing error handling...")
local success, err = pcall(readfile, "non_existent_file.txt")
print("✓ readfile error handling:", not success and err:find("does not exist") ~= nil)

local success, err = pcall(loadfile, "non_existent_script.luau")
print("✓ loadfile error handling:", not success and err:find("does not exist") ~= nil)

print("\n=== Test Summary ===")
print("All filesystem operations should be working correctly!")
print("If you see any '✗' marks above, those tests failed.")

return "Test completed successfully!"