#include "util/jwt.hpp"
#include "util/logger.hpp"

#include <openssl/hmac.h>
#include <openssl/evp.h>

#include <ctime>
#include <string>

// Base64URL encode/decode (no '=')
static std::string b64url_encode(const std::string& in) {
  std::string out;
  out.resize(4 * ((in.size() + 2) / 3));
  int len = EVP_EncodeBlock(reinterpret_cast<unsigned char*>(&out[0]),
                            reinterpret_cast<const unsigned char*>(in.data()),
                            (int)in.size());
  out.resize(len);
  for (char& c : out) { if (c == '+') c = '-'; else if (c == '/') c = '_'; }
  while (!out.empty() && out.back() == '=') out.pop_back();
  return out;
}

static std::string b64url_decode(const std::string& in) {
  std::string tmp = in;
  for (char& c : tmp) { if (c == '-') c = '+'; else if (c == '_') c = '/'; }
  while (tmp.size() % 4) tmp.push_back('=');

  std::string out;
  out.resize(3 * (tmp.size() / 4));
  int len = EVP_DecodeBlock(reinterpret_cast<unsigned char*>(&out[0]),
                            reinterpret_cast<const unsigned char*>(tmp.data()),
                            (int)tmp.size());
  if (len < 0) return {};
  while (!out.empty() && out.back() == '\0') out.pop_back();
  return out;
}

// HS256
static std::string hmac_sha256_raw(const std::string& data, const std::string& secret) {
  unsigned int len = 0;
  unsigned char out[EVP_MAX_MD_SIZE];
  HMAC(EVP_sha256(),
       secret.data(), (int)secret.size(),
       reinterpret_cast<const unsigned char*>(data.data()), data.size(),
       out, &len);
  return std::string(reinterpret_cast<char*>(out), len);
}

std::string jwt_sign_hs256(const json& payload_in, const std::string& secret, int expires_seconds) {
  json header = {{"alg","HS256"},{"typ","JWT"}};

  json payload = payload_in;
  payload["iat"] = (long long)std::time(nullptr);
  payload["exp"] = (long long)std::time(nullptr) + expires_seconds;

  std::string h = b64url_encode(header.dump());
  std::string p = b64url_encode(payload.dump());
  std::string msg = h + "." + p;

  std::string sig = hmac_sha256_raw(msg, secret);
  std::string s = b64url_encode(sig);

  LOGI("JWT signed for rollNo=" << payload.value("rollNo","(none)") << " exp_in=" << expires_seconds << "s");
  return msg + "." + s;
}

std::optional<json> jwt_verify_hs256(const std::string& token, const std::string& secret) {
  auto p1 = token.find('.');
  if (p1 == std::string::npos) return std::nullopt;
  auto p2 = token.find('.', p1 + 1);
  if (p2 == std::string::npos) return std::nullopt;

  std::string h = token.substr(0, p1);
  std::string p = token.substr(p1 + 1, p2 - (p1 + 1));
  std::string s = token.substr(p2 + 1);

  std::string msg = h + "." + p;
  std::string expected = b64url_encode(hmac_sha256_raw(msg, secret));
  if (expected != s) {
    LOGW("JWT verify failed: bad signature");
    return std::nullopt;
  }

  std::string payload_json = b64url_decode(p);
  if (payload_json.empty()) {
    LOGW("JWT verify failed: decode payload");
    return std::nullopt;
  }

  json payload = json::parse(payload_json, nullptr, false);
  if (payload.is_discarded()) {
    LOGW("JWT verify failed: invalid JSON payload");
    return std::nullopt;
  }

  long long exp = payload.value("exp", 0LL);
  if (exp <= (long long)std::time(nullptr)) {
    LOGW("JWT verify failed: expired");
    return std::nullopt;
  }

  LOGI("JWT verified rollNo=" << payload.value("rollNo","(none)"));
  return payload;
}