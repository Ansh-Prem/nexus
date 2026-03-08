#include "server/http_server.hpp"

#include <boost/beast.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/asio/strand.hpp>
#include <thread>
#include <vector>

#include "server/response.hpp"
#include "server/request.hpp"
#include "server/ws_session.hpp"
#include "util/logger.hpp"

namespace beast = boost::beast;
namespace http  = beast::http;
namespace websocket = beast::websocket;
namespace net   = boost::asio;
using tcp = net::ip::tcp;

// Session: handles a single TCP connection.
class HttpServer::Session : public std::enable_shared_from_this<Session> {
public:
  Session(tcp::socket socket, const Router& router, WsHub& hub, const std::string& jwt_secret)
    : stream_(std::move(socket)),
      strand_(stream_.get_executor()),
      router_(router),
      hub_(hub),
      jwt_secret_(jwt_secret) {}

  void run() { do_read(); }

private:
  beast::tcp_stream stream_;
  net::strand<net::any_io_executor> strand_;
  beast::flat_buffer buffer_;
  http::request<http::string_body> req_;

  const Router& router_;
  WsHub& hub_;
  std::string jwt_secret_;

  void do_read() {
    req_ = {};
    http::async_read(stream_, buffer_, req_,
      net::bind_executor(strand_,
        beast::bind_front_handler(&Session::on_read, shared_from_this())));
  }

  void on_read(beast::error_code ec, std::size_t) {
    if (ec == http::error::end_of_stream) return do_close();
    if (ec) {
      LOGW("HTTP read error: " << ec.message());
      return;
    }

    LOGI("HTTP " << req_.method_string() << " " << req_.target());

    // Upgrade to WebSocket at /ws
    if (websocket::is_upgrade(req_) && req_.target() == "/ws") {
      LOGI("Upgrading to WS /ws");
      auto ws = std::make_shared<WsSession>(stream_.release_socket(), hub_, jwt_secret_);
      ws->accept(std::move(req_));
      return;
    }

    // Normal HTTP request routing
    RequestContext ctx{req_, stream_.socket().remote_endpoint().address().to_string()};
    auto res = router_.dispatch(ctx);

    auto sp = std::make_shared<http::response<http::string_body>>(std::move(res));
    http::async_write(stream_, *sp,
      net::bind_executor(strand_,
        [self = shared_from_this(), sp](beast::error_code wec, std::size_t) {
          if (wec) {
            LOGW("HTTP write error: " << wec.message());
            return;
          }
          if (!sp->keep_alive()) self->do_close();
          else self->do_read();
        }));
  }

  void do_close() {
    beast::error_code ec;
    stream_.socket().shutdown(tcp::socket::shutdown_send, ec);
    LOGI("HTTP session closed");
  }
};

HttpServer::HttpServer(const std::string& host,
                       int port,
                       int threads,
                       const Router& router,
                       WsHub& hub,
                       std::string jwt_secret)
  : ioc_(threads),
    acceptor_(net::make_strand(ioc_)),
    threads_(threads),
    router_(router),
    hub_(hub),                     // ✅ store reference
    jwt_secret_(std::move(jwt_secret)) {

  tcp::endpoint endpoint{net::ip::make_address(host), static_cast<unsigned short>(port)};
  acceptor_.open(endpoint.protocol());
  acceptor_.set_option(net::socket_base::reuse_address(true));
  acceptor_.bind(endpoint);
  acceptor_.listen(net::socket_base::max_listen_connections);

  LOGI("Server bind/listen " << host << ":" << port);
}

void HttpServer::do_accept() {
  acceptor_.async_accept(net::make_strand(ioc_),
    [this](beast::error_code ec, tcp::socket socket) {
      if (ec) {
        LOGW("Accept error: " << ec.message());
      } else {
        LOGI("Accepted connection from " << socket.remote_endpoint().address().to_string());
        std::make_shared<Session>(std::move(socket), router_, hub_, jwt_secret_)->run();
      }
      do_accept();
    });
}

void HttpServer::run() {
  LOGI("Server starting threads=" << threads_);
  do_accept();

  std::vector<std::thread> v;
  v.reserve((threads_ > 1) ? (threads_ - 1) : 0);

  for (int i = 0; i < threads_ - 1; ++i)
    v.emplace_back([this]{ ioc_.run(); });

  ioc_.run();
  for (auto& t : v) t.join();
}