#pragma once
#include <boost/beast/http.hpp>
#include "json.hpp"

// Creates JSON HTTP response with common headers (CORS, JSON content-type).
inline boost::beast::http::response<boost::beast::http::string_body>
json_response(boost::beast::http::status status,
              const nlohmann::json& body,
              unsigned version,
              bool keep_alive) {
  namespace http = boost::beast::http;

  http::response<http::string_body> res{status, version};
  res.set(http::field::content_type, "application/json");
  res.set(http::field::access_control_allow_origin, "*");
  res.set(http::field::access_control_allow_headers, "Content-Type, Authorization");
  res.set(http::field::access_control_allow_methods, "GET, POST, OPTIONS");
  res.keep_alive(keep_alive);

  res.body() = body.dump();
  res.prepare_payload();
  return res;
}

// Simple CORS preflight response
inline boost::beast::http::response<boost::beast::http::string_body>
options_ok(unsigned version, bool keep_alive) {
  namespace http = boost::beast::http;

  http::response<http::string_body> res{http::status::no_content, version};
  res.set(http::field::access_control_allow_origin, "*");
  res.set(http::field::access_control_allow_headers, "Content-Type, Authorization");
  res.set(http::field::access_control_allow_methods, "GET, POST, OPTIONS");
  res.keep_alive(keep_alive);
  res.prepare_payload();
  return res;
}