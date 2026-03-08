#pragma once
#include <unordered_map>
#include <mutex>
#include <memory>
#include <string>

#include "json.hpp"
#include "util/logger.hpp"

using json = nlohmann::json;

class WsSessionBase {
public:
  virtual ~WsSessionBase() = default;
  virtual void send_text(const std::string& msg) = 0;
};

// WsHub: map rollNo -> session
class WsHub {
public:
  void join(const std::string& rollNo, std::shared_ptr<WsSessionBase> s) {
    std::lock_guard<std::mutex> lk(mu_);
    online_[rollNo] = s;
    LOGI("WS join rollNo=" << rollNo << " online=" << online_.size());
  }

  void leave(const std::string& rollNo, std::shared_ptr<WsSessionBase> s) {
    std::lock_guard<std::mutex> lk(mu_);
    auto it = online_.find(rollNo);
    if (it != online_.end() && it->second == s) {
      online_.erase(it);
      LOGI("WS leave rollNo=" << rollNo << " online=" << online_.size());
    }
  }

  void push_to(const std::string& rollNo, const json& event) {
    std::shared_ptr<WsSessionBase> s;
    {
      std::lock_guard<std::mutex> lk(mu_);
      auto it = online_.find(rollNo);
      if (it == online_.end()) {
        LOGI("WS push_to rollNo=" << rollNo << " offline (skip)");
        return;
      }
      s = it->second;
    }
    LOGI("WS push_to rollNo=" << rollNo << " type=" << event.value("type",""));
    s->send_text(event.dump());
  }

private:
  std::mutex mu_;
  std::unordered_map<std::string, std::shared_ptr<WsSessionBase>> online_;
};