#pragma once
#include <boost/asio.hpp>
#include <string>

#include "server/router.hpp"
#include "server/ws_hub.hpp"

// HttpServer:
// - Accepts TCP connections
// - Reads HTTP requests
// - Routes via Router
// - Upgrades to WebSocket at /ws
class HttpServer {
public:
  // ✅ hub passed in so handlers + server share same hub instance
  HttpServer(const std::string& host,
             int port,
             int threads,
             const Router& router,
             WsHub& hub,
             std::string jwt_secret);

  void run();

  WsHub& hub() { return hub_; } // allow handlers to push realtime messages

private:
  boost::asio::io_context ioc_;
  boost::asio::ip::tcp::acceptor acceptor_;
  int threads_;
  const Router& router_;

  WsHub& hub_;         // ✅ reference (not owned)
  std::string jwt_secret_;

  void do_accept();

  class Session;
};