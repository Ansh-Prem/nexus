#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <algorithm>

#include "json.hpp"
#include "util/logger.hpp"

#include "server/http_server.hpp"
#include "server/router.hpp"
#include "server/ws_hub.hpp"   // ✅ ADD
#include "db/mongo.hpp"

#include "handlers/user_handlers.hpp"
#include "handlers/auth_handlers.hpp"
#include "handlers/chat_handlers.hpp"

#if __has_include(<filesystem>)
  #include <filesystem>
  namespace fs = std::filesystem;
#endif

using json = nlohmann::json;

// Read entire file as string
static std::string read_file_text(const std::string& path) {
  std::ifstream f(path, std::ios::binary);
  if (!f) throw std::runtime_error("Cannot open config: " + path);
  std::ostringstream ss;
  ss << f.rdbuf();
  return ss.str();
}

// Strip UTF-8 BOM if present
static void strip_utf8_bom(std::string& s) {
  if (s.size() >= 3 &&
      (unsigned char)s[0] == 0xEF &&
      (unsigned char)s[1] == 0xBB &&
      (unsigned char)s[2] == 0xBF) {
    s.erase(0, 3);
    LOGI("Config: stripped UTF-8 BOM");
  }
}

// Remove C/C++ style comments: // ... and /* ... */
static std::string strip_comments(const std::string& in) {
  std::string out;
  out.reserve(in.size());

  enum class State { Normal, InString, Slash, LineComment, BlockComment, BlockStar, Escape };
  State st = State::Normal;

  for (size_t i = 0; i < in.size(); ++i) {
    char c = in[i];

    switch (st) {
      case State::Normal:
        if (c == '"') { out.push_back(c); st = State::InString; }
        else if (c == '/') { st = State::Slash; }
        else { out.push_back(c); }
        break;

      case State::Slash:
        if (c == '/') { st = State::LineComment; }
        else if (c == '*') { st = State::BlockComment; }
        else {
          out.push_back('/');
          out.push_back(c);
          st = State::Normal;
        }
        break;

      case State::LineComment:
        if (c == '\n') { out.push_back('\n'); st = State::Normal; }
        break;

      case State::BlockComment:
        if (c == '*') st = State::BlockStar;
        break;

      case State::BlockStar:
        if (c == '/') st = State::Normal;
        else if (c != '*') st = State::BlockComment;
        break;

      case State::InString:
        out.push_back(c);
        if (c == '\\') st = State::Escape;
        else if (c == '"') st = State::Normal;
        break;

      case State::Escape:
        out.push_back(c);
        st = State::InString;
        break;
    }
  }

  if (st == State::Slash) out.push_back('/');
  return out;
}

// Load config JSON with normalization and helpful logging
static json load_config(const std::string& path) {
  std::string text = read_file_text(path);

  // Normalize Windows CRLF -> LF
  text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());

  // Strip BOM if file was created by some Windows editors
  strip_utf8_bom(text);

  // Strip accidental comments
  text = strip_comments(text);

  return json::parse(text);
}

// Try common locations so running from backend/ or backend/build/ both work.
static std::string resolve_config_path(const std::string& argOrDefault) {
#if __has_include(<filesystem>)
  auto exists = [](const std::string& p) { return fs::exists(fs::path(p)); };

  if (!argOrDefault.empty() && exists(argOrDefault)) return argOrDefault;
  if (exists("config/app.json")) return "config/app.json";
  if (exists("../config/app.json")) return "../config/app.json";
  if (exists("../../config/app.json")) return "../../config/app.json";

  return argOrDefault.empty() ? "config/app.json" : argOrDefault;
#else
  return argOrDefault.empty() ? "config/app.json" : argOrDefault;
#endif
}

int main(int argc, char** argv) {
  try {
#if __has_include(<filesystem>)
    LOGI("CWD: " << fs::current_path().string());
#endif

    std::string argPath = (argc >= 2) ? argv[1] : "";
    std::string cfgPath = resolve_config_path(argPath);

    LOGI("Loading config from: " << cfgPath);

    auto cfg = load_config(cfgPath);

    const std::string host = cfg.value("host", "0.0.0.0");
    const int port = cfg.value("port", 8080);
    const int threads = cfg.value("threads", 4);
    const std::string mongo_uri = cfg.value("mongo_uri", "mongodb://localhost:27017");
    const std::string db_name = cfg.value("db_name", "chatApp");
    const std::string jwt_secret = cfg.value("jwt_secret", "dev_secret_change_me");

    LOGI("Config loaded host=" << host
        << " port=" << port
        << " threads=" << threads
        << " mongo_uri=" << mongo_uri
        << " db=" << db_name);

    Mongo mongo(mongo_uri, db_name);

    Router router;

    // ✅ One shared hub instance for WS + REST pushes
    WsHub hub;

    // ✅ Register all routes FIRST (no runtime ordering surprises)
    register_auth_routes(router, mongo, jwt_secret);
    register_user_routes(router, mongo);
    register_chat_routes(router, mongo, jwt_secret, hub);

    // ✅ Create server AFTER routes exist
    HttpServer server(host, port, threads, router, hub, jwt_secret);

    LOGI("Starting server...");
    server.run();
    return 0;

  } catch (const nlohmann::json::parse_error& e) {
    LOGE("Config JSON parse error: " << e.what());
    LOGE("Tip: config may contain hidden BOM/CRLF or accidental // comments.");
    return 1;
  } catch (const std::exception& e) {
    LOGE("Fatal exception: " << e.what());
    return 1;
  }
}