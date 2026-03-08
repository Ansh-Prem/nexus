#pragma once
#include <boost/beast/websocket.hpp>
#include <boost/beast/core.hpp>
#include <boost/asio.hpp>
#include <deque>
#include <memory>
#include <string>

#include "server/ws_hub.hpp"
#include "util/jwt.hpp"
#include "util/logger.hpp"
#include "json.hpp"

namespace beast = boost::beast;
namespace websocket = beast::websocket;
namespace net = boost::asio;
using tcp = net::ip::tcp;

// WsSession: one WS connection.
// Browser auth workaround: first message must be {"type":"auth","token":"..."}.
class WsSession : public WsSessionBase, public std::enable_shared_from_this<WsSession> {
public:
  WsSession(tcp::socket socket, WsHub& hub, std::string jwt_secret)
    : ws_(std::move(socket)), hub_(hub), jwt_secret_(std::move(jwt_secret)) {}

  void accept(beast::http::request<beast::http::string_body> req) {
    LOGI("WS upgrade accept()");
    ws_.set_option(websocket::stream_base::timeout::suggested(beast::role_type::server));
    ws_.async_accept(req, beast::bind_front_handler(&WsSession::on_accept, shared_from_this()));
  }

  void send_text(const std::string& msg) override {
    net::post(ws_.get_executor(),
      beast::bind_front_handler(&WsSession::queue_send, shared_from_this(), msg));
  }

private:
  websocket::stream<beast::tcp_stream> ws_;
  beast::flat_buffer buffer_;
  WsHub& hub_;
  std::string jwt_secret_;

  std::string roll_;
  bool authed_ = false;
  std::deque<std::string> outq_;

  void on_accept(beast::error_code ec) {
    if (ec) { LOGE("WS accept failed: " << ec.message()); return; }
    LOGI("WS accepted - waiting auth message");
    do_read();
  }

  void do_read() {
    ws_.async_read(buffer_, beast::bind_front_handler(&WsSession::on_read, shared_from_this()));
  }

  void on_read(beast::error_code ec, std::size_t) {
    if (ec) { LOGW("WS read ended: " << ec.message()); cleanup(); return; }

    std::string text = beast::buffers_to_string(buffer_.data());
    buffer_.consume(buffer_.size());

    if (!authed_) {
      auto j = nlohmann::json::parse(text, nullptr, false);
      if (!j.is_discarded() && j.value("type","") == "auth") {
        std::string token = j.value("token","");
        LOGI("WS auth token_len=" << token.size());

        auto payload = jwt_verify_hs256(token, jwt_secret_);
        if (payload) {
          roll_ = payload->value("rollNo","");
          if (!roll_.empty()) {
            authed_ = true;
            hub_.join(roll_, shared_from_this());
            send_text(nlohmann::json({{"type","auth_ok"},{"rollNo",roll_}}).dump());
            LOGI("WS auth_ok rollNo=" << roll_);
            do_read();
            return;
          }
        }
      }
      send_text(nlohmann::json({{"type","auth_error"},{"message","Invalid token"}}).dump());
      LOGW("WS auth failed - closing");
      cleanup();
      return;
    }

    // After auth you can handle client commands; currently ignored.
    LOGI("WS recv ignored payload_len=" << text.size());
    do_read();
  }

  void queue_send(std::string msg) {
    outq_.push_back(std::move(msg));
    if (outq_.size() > 1) return;

    ws_.text(true);
    ws_.async_write(net::buffer(outq_.front()),
      beast::bind_front_handler(&WsSession::on_write, shared_from_this()));
  }

  void on_write(beast::error_code ec, std::size_t) {
    if (ec) { LOGW("WS write failed: " << ec.message()); cleanup(); return; }

    outq_.pop_front();
    if (!outq_.empty()) {
      ws_.text(true);
      ws_.async_write(net::buffer(outq_.front()),
        beast::bind_front_handler(&WsSession::on_write, shared_from_this()));
    }
  }

  void cleanup() {
    if (authed_ && !roll_.empty()) hub_.leave(roll_, shared_from_this());
    beast::error_code ec;
    ws_.close(websocket::close_code::normal, ec);
    LOGI("WS closed");
  }
};