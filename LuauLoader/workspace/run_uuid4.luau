local uuid = require("uuid4")


print(uuid.generate())  -- ex: "d3f28b8a-4e56-4f6d-8e9a-74d3c3b9c4a1"


print(uuid.generate_hex())  -- ex: "a3f45e2b830d4a7c9b1e6d8f2c5a9b4e"


print(uuid.is_valid("d3f28b8a-4e56-4f6d-8e9a-74d3c3b9c4a1"))  -- true
print("test passed")