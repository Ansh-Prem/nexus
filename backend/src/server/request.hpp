#pragma once
#include <boost/beast/http.hpp>
#include <string>

// RequestContext wraps a request with useful metadata.
// We log remote_ip and need req.version/keep_alive often.
struct RequestContext {
  boost::beast::http::request<boost::beast::http::string_body> req;
  std::string remote_ip;
};