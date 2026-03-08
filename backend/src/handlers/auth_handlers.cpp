#include "handlers/auth_handlers.hpp"

#include "server/response.hpp"
#include "util/validate.hpp"
#include "util/crypto.hpp"
#include "util/jwt.hpp"
#include "util/logger.hpp"
#include "json.hpp"

namespace http = boost::beast::http;
using json = nlohmann::json;

static json parse_body(const RequestContext& ctx) {
  if (ctx.req.body().empty()) return json::object();
  return json::parse(ctx.req.body());
}

void register_auth_routes(Router& r, Mongo& mongo, const std::string& jwt_secret) {

  // POST /register
  r.add(http::verb::post, "/register", [&mongo](const RequestContext& ctx) {
    LOGI("Route hit: POST /register from " << ctx.remote_ip);

    try {
      auto body = parse_body(ctx);

      std::string name     = body.value("name", "");
      std::string rollNo   = body.value("rollNo", "");
      std::string email    = body.value("email", "");
      std::string phone    = body.value("phone", "");
      std::string password = body.value("password", "");

      if (name.empty() || rollNo.empty() || email.empty() || phone.empty() || password.empty()) {
        return json_response(http::status::bad_request,
          json{{"status","error"},{"message","Missing fields"}},
          ctx.req.version(), ctx.req.keep_alive());
      }

      if (!valid_roll(rollNo)) {
        return json_response(http::status::bad_request,
          json{{"status","error"},{"message","Invalid rollNo"}},
          ctx.req.version(), ctx.req.keep_alive());
      }

      if (!valid_email_basic(email)) {
        return json_response(http::status::bad_request,
          json{{"status","error"},{"message","Invalid email"}},
          ctx.req.version(), ctx.req.keep_alive());
      }

      if (mongo.roll_exists(rollNo)) {
        return json_response(http::status::conflict,
          json{{"status","error"},{"message","Roll number already exists"}},
          ctx.req.version(), ctx.req.keep_alive());
      }

      auto hr = hash_password(password);

      json user = json{
        {"name", name},
        {"rollNo", rollNo},
        {"email", email},
        {"phone", phone},
        {"passwordSalt", hr.salt_hex},
        {"passwordHash", hr.hash_hex}
      };

      if (!mongo.insert_user(user)) {
        return json_response(http::status::internal_server_error,
          json{{"status","error"},{"message","DB insert failed"}},
          ctx.req.version(), ctx.req.keep_alive());
      }

      LOGI("Registered user rollNo=" << rollNo);
      return json_response(http::status::ok,
        json{{"status","success"},{"message","User registered successfully"}},
        ctx.req.version(), ctx.req.keep_alive());

    } catch (...) {
      return json_response(http::status::bad_request,
        json{{"status","error"},{"message","Invalid JSON"}},
        ctx.req.version(), ctx.req.keep_alive());
    }
  });

  // POST /login
  r.add(http::verb::post, "/login", [&mongo, &jwt_secret](const RequestContext& ctx) {
    LOGI("Route hit: POST /login from " << ctx.remote_ip);

    try {
      auto body = parse_body(ctx);

      std::string rollNo   = body.value("rollNo", "");
      std::string password = body.value("password", "");

      if (rollNo.empty() || password.empty()) {
        return json_response(http::status::bad_request,
          json{{"status","error"},{"message","Missing rollNo/password"}},
          ctx.req.version(), ctx.req.keep_alive());
      }

      auto userOpt = mongo.get_user_by_roll(rollNo);
      if (!userOpt) {
        return json_response(http::status::unauthorized,
          json{{"status","error"},{"message","Invalid credentials"}},
          ctx.req.version(), ctx.req.keep_alive());
      }

      json user = *userOpt;

      if (!verify_password(password, user.value("passwordSalt",""), user.value("passwordHash",""))) {
        return json_response(http::status::unauthorized,
          json{{"status","error"},{"message","Invalid credentials"}},
          ctx.req.version(), ctx.req.keep_alive());
      }

      std::string token = jwt_sign_hs256(json{{"rollNo", rollNo}}, jwt_secret, 7 * 24 * 3600);

      json resp = json{
        {"status","success"},
        {"message","Login successful"},
        {"token", token},
        {"user", json{
          {"name",  user.value("name","")},
          {"rollNo", user.value("rollNo","")},
          {"email", user.value("email","")}
        }}
      };

      LOGI("Login OK rollNo=" << rollNo);
      return json_response(http::status::ok, resp, ctx.req.version(), ctx.req.keep_alive());

    } catch (...) {
      return json_response(http::status::bad_request,
        json{{"status","error"},{"message","Invalid JSON"}},
        ctx.req.version(), ctx.req.keep_alive());
    }
  });

  // GET /health
  r.add(http::verb::get, "/health", [](const RequestContext& ctx) {
    LOGI("Route hit: GET /health");
    return json_response(http::status::ok,
      json{{"ok",true},{"service","nexus"}},
      ctx.req.version(), ctx.req.keep_alive());
  });
}