#pragma once
#include <string>
#include <optional>
#include "json.hpp"

using json = nlohmann::json;

// -----------------------------
// JWT HS256 signing + verification
// - Sign: creates header.payload.signature
// - Verify: checks signature + exp
// Why: secure stateless auth for REST APIs.
// -----------------------------
std::string jwt_sign_hs256(const json& payload, const std::string& secret, int expires_seconds);
std::optional<json> jwt_verify_hs256(const std::string& token, const std::string& secret);