#pragma once
#include <boost/beast/http.hpp>
#include <functional>
#include <string>
#include <vector>
#include "server/request.hpp"

// Router: maps (HTTP method + path pattern) to handler function.
// Supports:
// - exact path: "/login"
// - wildcard suffix: "/messages/*" matches "/messages/a/b"
class Router {
public:
  using Handler = std::function<boost::beast::http::response<boost::beast::http::string_body>(const RequestContext&)>;

  void add(boost::beast::http::verb method, const std::string& pattern, Handler h);

  // dispatch finds best match, runs handler, or returns 404.
  boost::beast::http::response<boost::beast::http::string_body> dispatch(const RequestContext& ctx) const;

private:
  struct Route {
    boost::beast::http::verb method;
    std::string pattern;
    bool wildcard; // pattern ends with "/*"
    Handler handler;
  };

  std::vector<Route> routes_;
};