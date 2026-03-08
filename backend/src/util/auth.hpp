#pragma once
#include <optional>
#include <string>

#include "server/request.hpp"
#include "util/jwt.hpp"
#include "util/logger.hpp"

// Reads Authorization: Bearer <JWT>
inline std::optional<std::string> extract_bearer_token(const RequestContext& ctx) {
  auto it = ctx.req.find(boost::beast::http::field::authorization);
  if (it == ctx.req.end()) {
    LOGW("Authorization header missing");
    return std::nullopt;
  }

  std::string v(it->value());

  const std::string pref = "Bearer ";
  if (v.rfind(pref, 0) != 0) {
    LOGW("Authorization header not Bearer scheme: " << v);
    return std::nullopt;
  }

  std::string token = v.substr(pref.size());
  if (token.empty()) {
    LOGW("Bearer token empty");
    return std::nullopt;
  }

  LOGI("Bearer token extracted len=" << token.size());
  return token;
}

// Verifies JWT and returns roll from payload.
// Accept rollNo/rollno/roll to avoid mismatch.
inline std::optional<std::string> require_roll_from_jwt(const RequestContext& ctx, const std::string& secret) {
  auto tok = extract_bearer_token(ctx);
  if (!tok) {
    LOGW("JWT missing (no bearer token)");
    return std::nullopt;
  }

  auto payload = jwt_verify_hs256(*tok, secret);
  if (!payload) {
    LOGW("JWT verify failed");
    return std::nullopt;
  }

  std::string roll = payload->value("rollNo", "");
  if (roll.empty()) roll = payload->value("rollno", "");
  if (roll.empty()) roll = payload->value("roll", "");

  if (roll.empty()) {
    LOGW("JWT payload missing rollNo/rollno/roll");
    return std::nullopt;
  }

  LOGI("JWT OK roll=" << roll);
  return roll;
}