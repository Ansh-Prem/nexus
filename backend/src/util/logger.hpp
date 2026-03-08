#pragma once
#include <iostream>
#include <sstream>
#include <string>
#include <chrono>
#include <ctime>
#include <iomanip>

// ---------- Logger ----------
// Prints: [YYYY-MM-DD HH:MM:SS] [LEVEL] file:line func() - message
inline std::string log_now() {
  using namespace std::chrono;
  auto t = system_clock::to_time_t(system_clock::now());
  std::tm tm{};
#ifdef _WIN32
  localtime_s(&tm, &t);
#else
  localtime_r(&t, &tm);
#endif
  std::ostringstream oss;
  oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
  return oss.str();
}

#define LOG_LEVEL(level, msg) do { \
  std::ostringstream _oss; _oss << msg; \
  std::cout << "[" << log_now() << "] [" << level << "] " \
            << __FILE__ << ":" << __LINE__ << " " << __func__ \
            << "() - " << _oss.str() << std::endl; \
} while(0)

#define LOGI(msg) LOG_LEVEL("INFO", msg)
#define LOGW(msg) LOG_LEVEL("WARN", msg)
#define LOGE(msg) LOG_LEVEL("ERROR", msg)