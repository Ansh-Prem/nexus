#pragma once
#include <string>
#include <regex>

// Basic roll validation: allows digits+letters, length 2..16.
// You can tighten this to IIT formats later.
inline bool valid_roll(const std::string& roll) {
  static const std::regex re("^[A-Za-z0-9]{2,16}$");
  return std::regex_match(roll, re);
}

// Basic email validation (not perfect but enough for demo).
inline bool valid_email_basic(const std::string& email) {
  static const std::regex re(R"(^[A-Za-z0-9._%+\-]+@[A-Za-z0-9.\-]+\.[A-Za-z]{2,}$)");
  return std::regex_match(email, re);
}