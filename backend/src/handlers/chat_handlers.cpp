#include "handlers/chat_handlers.hpp"

#include "server/response.hpp"
#include "util/auth.hpp"
#include "util/logger.hpp"
#include "json.hpp"

#include <vector>
#include <string>

namespace http = boost::beast::http;
using json = nlohmann::json;

static json parse_body(const RequestContext& ctx) {
  if (ctx.req.body().empty()) return json::object();
  return json::parse(ctx.req.body());
}

static std::vector<std::string> split_path(const std::string& p) {
  std::vector<std::string> parts;
  std::string cur;
  for (char c : p) {
    if (c == '/') { if (!cur.empty()) { parts.push_back(cur); cur.clear(); } }
    else cur.push_back(c);
  }
  if (!cur.empty()) parts.push_back(cur);
  return parts;
}

void register_chat_routes(Router& r, Mongo& mongo, const std::string& jwt_secret, WsHub& hub) {

  // POST /start-chat
  r.add(http::verb::post, "/start-chat", [&mongo, &jwt_secret](const RequestContext& ctx) {
    LOGI("Route hit: POST /start-chat");

    auto me = require_roll_from_jwt(ctx, jwt_secret);
    if (!me) {
      return json_response(http::status::unauthorized,
        json{{"status","error"},{"message","Unauthorized"}},
        ctx.req.version(), ctx.req.keep_alive());
    }

    try {
      auto body = parse_body(ctx);
      std::string sender = body.value("senderRoll","");
      std::string receiver = body.value("receiverRoll","");

      if (*me != sender) {
        return json_response(http::status::forbidden,
          json{{"status","error"},{"message","Token rollNo does not match sender"}},
          ctx.req.version(), ctx.req.keep_alive());
      }

      if (sender.empty() || receiver.empty()) {
        return json_response(http::status::bad_request,
          json{{"status","error"},{"message","Missing senderRoll/receiverRoll"}},
          ctx.req.version(), ctx.req.keep_alive());
      }

      if (!mongo.roll_exists(receiver)) {
        return json_response(http::status::not_found,
          json{{"status","error"},{"message","Receiver roll not found"}},
          ctx.req.version(), ctx.req.keep_alive());
      }

      auto res = mongo.start_chat(sender, receiver);
      LOGI("start-chat OK sender=" << sender << " receiver=" << receiver);
      return json_response(http::status::ok, res, ctx.req.version(), ctx.req.keep_alive());

    } catch (...) {
      return json_response(http::status::bad_request,
        json{{"status","error"},{"message","Invalid JSON"}},
        ctx.req.version(), ctx.req.keep_alive());
    }
  });

  // POST /send-message
  r.add(http::verb::post, "/send-message", [&mongo, &hub, &jwt_secret](const RequestContext& ctx) {
    LOGI("Route hit: POST /send-message");

    auto me = require_roll_from_jwt(ctx, jwt_secret);
    if (!me) {
      return json_response(http::status::unauthorized,
        json{{"status","error"},{"message","Unauthorized"}},
        ctx.req.version(), ctx.req.keep_alive());
    }

    try {
      auto body = parse_body(ctx);
      std::string sender = body.value("sender","");
      std::string receiver = body.value("receiver","");
      std::string message = body.value("message","");

      if (*me != sender) {
        return json_response(http::status::forbidden,
          json{{"status","error"},{"message","Token rollNo does not match sender"}},
          ctx.req.version(), ctx.req.keep_alive());
      }

      if (sender.empty() || receiver.empty() || message.empty()) {
        return json_response(http::status::bad_request,
          json{{"status","error"},{"message","Missing sender/receiver/message"}},
          ctx.req.version(), ctx.req.keep_alive());
      }

      if (!mongo.roll_exists(receiver)) {
        return json_response(http::status::not_found,
          json{{"status","error"},{"message","Receiver roll not found"}},
          ctx.req.version(), ctx.req.keep_alive());
      }

      if (!mongo.insert_message(sender, receiver, message)) {
        return json_response(http::status::internal_server_error,
          json{{"status","error"},{"message","DB insert failed"}},
          ctx.req.version(), ctx.req.keep_alive());
      }

      // ✅ WS push payload must be real json object
      hub.push_to(receiver, json{
        {"type","message"},
        {"sender", sender},
        {"receiver", receiver},
        {"message", message}
      });

      LOGI("send-message OK sender=" << sender << " receiver=" << receiver);
      return json_response(http::status::ok,
        json{{"status","success"},{"message","Message sent"}},
        ctx.req.version(), ctx.req.keep_alive());

    } catch (...) {
      return json_response(http::status::bad_request,
        json{{"status","error"},{"message","Invalid JSON"}},
        ctx.req.version(), ctx.req.keep_alive());
    }
  });

  // GET /messages/{roll1}/{roll2}
  r.add(http::verb::get, "/messages/*", [&mongo, &jwt_secret](const RequestContext& ctx) {
    LOGI("Route hit: GET /messages/*");

    auto me = require_roll_from_jwt(ctx, jwt_secret);
    if (!me) {
      return json_response(http::status::unauthorized,
        json{{"status","error"},{"message","Unauthorized"}},
        ctx.req.version(), ctx.req.keep_alive());
    }

    std::string target = std::string(ctx.req.target());
    auto parts = split_path(target);
    if (parts.size() != 3 || parts[0] != "messages") {
      return json_response(http::status::bad_request,
        json{{"status","error"},{"message","Invalid path"}},
        ctx.req.version(), ctx.req.keep_alive());
    }

    const std::string a = parts[1], b = parts[2];
    if (*me != a && *me != b) {
      return json_response(http::status::forbidden,
        json{{"status","error"},{"message","Forbidden"}},
        ctx.req.version(), ctx.req.keep_alive());
    }

    auto res = mongo.get_messages(a, b);
    return json_response(http::status::ok, res, ctx.req.version(), ctx.req.keep_alive());
  });

  // GET /chat-list/{rollNo}
  r.add(http::verb::get, "/chat-list/*", [&mongo, &jwt_secret](const RequestContext& ctx) {
    LOGI("Route hit: GET /chat-list/*");

    auto me = require_roll_from_jwt(ctx, jwt_secret);
    if (!me) {
      return json_response(http::status::unauthorized,
        json{{"status","error"},{"message","Unauthorized"}},
        ctx.req.version(), ctx.req.keep_alive());
    }

    std::string target = std::string(ctx.req.target());
    auto parts = split_path(target);
    if (parts.size() != 2 || parts[0] != "chat-list") {
      return json_response(http::status::bad_request,
        json{{"status","error"},{"message","Invalid path"}},
        ctx.req.version(), ctx.req.keep_alive());
    }

    if (*me != parts[1]) {
      return json_response(http::status::forbidden,
        json{{"status","error"},{"message","Forbidden"}},
        ctx.req.version(), ctx.req.keep_alive());
    }

    auto res = mongo.get_chat_list(parts[1]);
    return json_response(http::status::ok, res, ctx.req.version(), ctx.req.keep_alive());
  });
}