#pragma once

#include <string>
#include <optional>

#include <mongocxx/client.hpp>
#include <mongocxx/instance.hpp>
#include <mongocxx/database.hpp>
#include <mongocxx/uri.hpp>

#include <bsoncxx/document/value.hpp>

#include "json.hpp"

// MongoDB wrapper used by handlers
class Mongo {
public:
  Mongo(const std::string& uri, const std::string& db_name);

  // ---- Users ----
  bool roll_exists(const std::string& rollNo);
  std::optional<nlohmann::json> get_user_by_roll(const std::string& rollNo);
  bool insert_user(const nlohmann::json& user_doc);

  // Used by Sidebar identity lookup (safe profile)
  std::optional<bsoncxx::document::value> find_user_by_roll(const std::string& rollNo);

  // ---- Chats/Messages ----
  nlohmann::json start_chat(const std::string& a, const std::string& b);
  bool insert_message(const std::string& sender, const std::string& receiver, const std::string& message);
  nlohmann::json get_messages(const std::string& a, const std::string& b);
  nlohmann::json get_chat_list(const std::string& rollNo);

private:
  static mongocxx::instance inst_;   // one per process
  mongocxx::client client_;
  mongocxx::database db_;

  std::string chat_id_for(const std::string& a, const std::string& b);
};