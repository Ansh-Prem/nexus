#include "handlers/user_handlers.hpp"

#include "server/response.hpp"
#include "util/logger.hpp"
#include "json.hpp"

#include <string>
#include <vector>

#include <bsoncxx/document/view.hpp>

namespace http = boost::beast::http;
using json = nlohmann::json;

// split_path("/user/2302CS01") -> ["user","2302CS01"]
static std::vector<std::string> split_path(const std::string& p) {
  std::vector<std::string> parts;
  std::string cur;
  for (char c : p) {
    if (c == '/') {
      if (!cur.empty()) { parts.push_back(cur); cur.clear(); }
    } else {
      cur.push_back(c);
    }
  }
  if (!cur.empty()) parts.push_back(cur);
  return parts;
}

// Safely read a BSON string field.
static std::string bson_str(bsoncxx::document::view v, const char* key) {
  auto el = v[key];
  if (!el) return "";
  try {
    return std::string(el.get_string().value);
  } catch (...) {
    return "";
  }
}

void register_user_routes(Router& r, Mongo& mongo) {

  // GET /user/{rollNo}
  r.add(http::verb::get, "/user/*", [&mongo](const RequestContext& ctx) {
    LOGI("Route hit: GET /user/*");

    std::string target = std::string(ctx.req.target());
    auto parts = split_path(target);

    if (parts.size() != 2 || parts[0] != "user") {
      return json_response(
        http::status::bad_request,
        json{{"status","error"},{"message","Invalid path"}},
        ctx.req.version(),
        ctx.req.keep_alive()
      );
    }

    const std::string rollNo = parts[1];
    if (rollNo.empty()) {
      return json_response(
        http::status::bad_request,
        json{{"status","error"},{"message","Missing rollNo"}},
        ctx.req.version(),
        ctx.req.keep_alive()
      );
    }

    auto docOpt = mongo.find_user_by_roll(rollNo);
    if (!docOpt) {
      return json_response(
        http::status::not_found,
        json{{"status","error"},{"message","User not found"}},
        ctx.req.version(),
        ctx.req.keep_alive()
      );
    }

    auto view = docOpt->view();

    // Safe fields only (no passwordHash/passwordSalt)
    json user = json{
      {"rollNo", bson_str(view, "rollNo")},
      {"name",   bson_str(view, "name")},
      {"email",  bson_str(view, "email")},
      {"phone",  bson_str(view, "phone")}
    };

    return json_response(
      http::status::ok,
      json{{"status","success"},{"user", user}},
      ctx.req.version(),
      ctx.req.keep_alive()
    );
  });
}