#pragma once
#include <string>

// Password hashing result: store salt + hash in DB.
struct HashResult {
  std::string salt_hex;
  std::string hash_hex;
};

// Hash password using PBKDF2-HMAC-SHA256.
// Why: store safe derived key instead of plaintext password.
HashResult hash_password(const std::string& password);

// Verify password by recomputing PBKDF2 with stored salt.
bool verify_password(const std::string& password,
                     const std::string& salt_hex,
                     const std::string& hash_hex);