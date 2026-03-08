#include "util/crypto.hpp"
#include "util/logger.hpp"

#include <openssl/evp.h>
#include <openssl/rand.h>
#include <sstream>
#include <iomanip>
#include <vector>

// ---- helpers: hex encode/decode ----
static std::string hex_encode(const unsigned char* data, size_t n) {
  std::ostringstream oss;
  for (size_t i = 0; i < n; ++i) oss << std::hex << std::setw(2) << std::setfill('0') << (int)data[i];
  return oss.str();
}

static std::vector<unsigned char> hex_decode(const std::string& hex) {
  std::vector<unsigned char> out;
  out.reserve(hex.size()/2);
  for (size_t i=0;i+1<hex.size();i+=2) {
    unsigned int b;
    std::stringstream ss;
    ss << std::hex << hex.substr(i,2);
    ss >> b;
    out.push_back((unsigned char)b);
  }
  return out;
}

HashResult hash_password(const std::string& password) {
  // Salt + PBKDF2 parameters
  const int salt_len = 16;
  const int iters = 100000;            // resume-heavy: strong iteration count
  const int dk_len = 32;               // 256-bit derived key

  unsigned char salt[salt_len];
  RAND_bytes(salt, salt_len);

  unsigned char dk[dk_len];
  PKCS5_PBKDF2_HMAC(password.c_str(), (int)password.size(),
                    salt, salt_len,
                    iters,
                    EVP_sha256(),
                    dk_len, dk);

  HashResult r;
  r.salt_hex = hex_encode(salt, salt_len);
  r.hash_hex = hex_encode(dk, dk_len);

  LOGI("hash_password() salt_len=" << salt_len << " iters=" << iters);
  return r;
}

bool verify_password(const std::string& password,
                     const std::string& salt_hex,
                     const std::string& hash_hex) {
  const int iters = 100000;
  const int dk_len = 32;

  auto salt = hex_decode(salt_hex);
  auto expected = hex_decode(hash_hex);

  if (salt.empty() || expected.size() != (size_t)dk_len) return false;

  unsigned char dk[dk_len];
  PKCS5_PBKDF2_HMAC(password.c_str(), (int)password.size(),
                    salt.data(), (int)salt.size(),
                    iters,
                    EVP_sha256(),
                    dk_len, dk);

  // constant-time compare
  unsigned char diff = 0;
  for (int i=0;i<dk_len;i++) diff |= (dk[i] ^ expected[i]);

  bool ok = (diff == 0);
  LOGI("verify_password() -> " << (ok ? "OK" : "FAIL"));
  return ok;
}