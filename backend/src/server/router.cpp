#include "server/router.hpp"
#include "server/response.hpp"
#include "util/logger.hpp"

namespace http = boost::beast::http;

static bool ends_with(const std::string& s, const std::string& suf) {
  return s.size() >= suf.size() && s.compare(s.size() - suf.size(), suf.size(), suf) == 0;
}

static bool starts_with(const std::string& s, const std::string& pref) {
  return s.size() >= pref.size() && s.compare(0, pref.size(), pref) == 0;
}

void Router::add(http::verb method, const std::string& pattern, Handler h) {
  Route r;
  r.method = method;
  r.pattern = pattern;
  r.wildcard = ends_with(pattern, "/*");
  r.handler = std::move(h);
  routes_.push_back(std::move(r));

  LOGI("Route registered: " << http::to_string(method) << " " << pattern);
}

http::response<http::string_body> Router::dispatch(const RequestContext& ctx) const {
  const std::string target = std::string(ctx.req.target());
  const http::verb method = ctx.req.method();

  // Handle CORS preflight globally
  if (method == http::verb::options) {
    LOGI("CORS preflight OPTIONS " << target);
    return options_ok(ctx.req.version(), ctx.req.keep_alive());
  }

  for (const auto& r : routes_) {
    if (r.method != method) continue;

    if (!r.wildcard) {
      if (r.pattern == target) {
        LOGI("Dispatch match exact: " << http::to_string(method) << " " << target);
        return r.handler(ctx);
      }
    } else {
      std::string prefix = r.pattern.substr(0, r.pattern.size() - 1); // keep trailing '/'
      if (starts_with(target, prefix)) {
        LOGI("Dispatch match wildcard: " << http::to_string(method) << " " << target << " via " << r.pattern);
        return r.handler(ctx);
      }
    }
  }

  LOGW("No route for: " << http::to_string(method) << " " << target);
  return json_response(http::status::not_found,
    nlohmann::json{{"status","error"},{"message","Not Found"}},
    ctx.req.version(), ctx.req.keep_alive());
}