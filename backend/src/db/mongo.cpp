#include "db/mongo.hpp"
#include "util/logger.hpp"

#include "json.hpp"

#include <bsoncxx/json.hpp>
#include <bsoncxx/types.hpp>

#include <bsoncxx/builder/basic/document.hpp>
#include <bsoncxx/builder/basic/array.hpp>
#include <bsoncxx/builder/basic/kvp.hpp>

#include <mongocxx/options/index.hpp>
#include <mongocxx/options/find.hpp>
#include <mongocxx/options/update.hpp>

#include <algorithm>
#include <chrono>

using json = nlohmann::json;
using bsoncxx::builder::basic::kvp;
using bsoncxx::builder::basic::make_document;
using bsoncxx::builder::basic::make_array;

mongocxx::instance Mongo::inst_{}; // ✅ exactly once

// Convert BSON doc -> JSON object
static json from_bson_view(const bsoncxx::document::view& v) {
  return json::parse(bsoncxx::to_json(v));
}

Mongo::Mongo(const std::string& uri, const std::string& dbname)
  : client_(mongocxx::uri{uri}), db_(client_[dbname]) {

  LOGI("Mongo connected uri=" << uri << " db=" << dbname);

  // ---- Indexes ----
  auto users = db_["users"];
  users.create_index(make_document(kvp("rollNo", 1)), mongocxx::options::index{}.unique(true));
  users.create_index(make_document(kvp("email", 1)),  mongocxx::options::index{}.unique(true));

  auto chats = db_["chats"];
  chats.create_index(make_document(kvp("chatId", 1)), mongocxx::options::index{}.unique(true));
  chats.create_index(make_document(kvp("participants", 1)));
  chats.create_index(make_document(kvp("updatedAt", -1)));

  auto msgs = db_["messages"];
  msgs.create_index(make_document(kvp("chatId", 1), kvp("timestamp", 1)));

  LOGI("Mongo indexes ensured");
}

std::string Mongo::chat_id_for(const std::string& a, const std::string& b) {
  std::string x = a, y = b;
  if (y < x) std::swap(x, y);
  return x + "_" + y;
}

// -----------------------------
// USERS
// -----------------------------
bool Mongo::roll_exists(const std::string& rollNo) {
  auto users = db_["users"];
  auto doc = users.find_one(make_document(kvp("rollNo", rollNo)));
  LOGI("roll_exists rollNo=" << rollNo << " -> " << (doc ? "true" : "false"));
  return (bool)doc;
}

std::optional<json> Mongo::get_user_by_roll(const std::string& rollNo) {
  auto users = db_["users"];
  auto doc = users.find_one(make_document(kvp("rollNo", rollNo)));
  LOGI("get_user_by_roll rollNo=" << rollNo << " found=" << (doc ? "yes" : "no"));
  if (!doc) return std::nullopt;
  return from_bson_view(doc->view());
}

bool Mongo::insert_user(const json& user_doc) {
  auto users = db_["users"];
  auto res = users.insert_one(bsoncxx::from_json(user_doc.dump()));
  LOGI("insert_user rollNo=" << user_doc.value("rollNo", "") << " ok=" << (res ? "yes" : "no"));
  return (bool)res;
}

// Used by /user/{rollNo} for Sidebar lookup
std::optional<bsoncxx::document::value>
Mongo::find_user_by_roll(const std::string& rollNo) {
  auto users = db_["users"];

  bsoncxx::builder::basic::document filter;
  filter.append(kvp("rollNo", rollNo));

  auto doc = users.find_one(filter.view());
  if (!doc) return std::nullopt;

  return *doc; // ✅ correct (document::value copy)
}

// -----------------------------
// CHATS / MESSAGES
// -----------------------------
json Mongo::start_chat(const std::string& a, const std::string& b) {
  const std::string chatId = chat_id_for(a, b);
  auto chats = db_["chats"];

  auto now = bsoncxx::types::b_date(std::chrono::system_clock::now());

  // Upsert chat if missing
  chats.update_one(
    make_document(kvp("chatId", chatId)),
    make_document(kvp("$setOnInsert", make_document(
      kvp("chatId", chatId),
      kvp("participants", make_array(a, b)),
      kvp("lastMessage", ""),
      kvp("updatedAt", now)
    ))),
    mongocxx::options::update{}.upsert(true)
  );

  LOGI("start_chat chatId=" << chatId << " a=" << a << " b=" << b);
  return json{{"status","success"},{"chatId", chatId}};
}

bool Mongo::insert_message(const std::string& sender,
                           const std::string& receiver,
                           const std::string& message) {
  const std::string chatId = chat_id_for(sender, receiver);

  auto msgs  = db_["messages"];
  auto chats = db_["chats"];
  auto now   = bsoncxx::types::b_date(std::chrono::system_clock::now());

  bsoncxx::builder::basic::document msgdoc;
  msgdoc.append(
    kvp("chatId", chatId),
    kvp("sender", sender),
    kvp("receiver", receiver),
    kvp("message", message),
    kvp("timestamp", now)
  );

  auto res = msgs.insert_one(msgdoc.view());
  if (!res) {
    LOGE("insert_message failed chatId=" << chatId);
    return false;
  }

  // ✅ Update chat preview WITHOUT overwriting participants each time.
  // Also safe if chat didn't exist yet: participants set only on insert.
  chats.update_one(
    make_document(kvp("chatId", chatId)),
    make_document(
      kvp("$set", make_document(
        kvp("lastMessage", message),
        kvp("updatedAt", now)
      )),
      kvp("$setOnInsert", make_document(
        kvp("chatId", chatId),
        kvp("participants", make_array(sender, receiver))
      ))
    ),
    mongocxx::options::update{}.upsert(true)
  );

  LOGI("insert_message chatId=" << chatId << " sender=" << sender << " receiver=" << receiver);
  return true;
}

json Mongo::get_messages(const std::string& a, const std::string& b) {
  const std::string chatId = chat_id_for(a, b);
  auto msgs = db_["messages"];

  mongocxx::options::find opts;
  opts.sort(make_document(kvp("timestamp", 1)));

  json arr = json::array();
  auto cursor = msgs.find(make_document(kvp("chatId", chatId)), opts);
  for (auto&& doc : cursor) arr.push_back(from_bson_view(doc));

  LOGI("get_messages chatId=" << chatId << " count=" << arr.size());
  return json{{"status","success"},{"chatId", chatId},{"messages", arr}};
}

json Mongo::get_chat_list(const std::string& rollNo) {
  auto chats = db_["chats"];

  mongocxx::options::find opts;
  opts.sort(make_document(kvp("updatedAt", -1)));

  json out = json::array();
  auto cursor = chats.find(make_document(kvp("participants", rollNo)), opts);

  for (auto&& doc : cursor) {
    json c = from_bson_view(doc);

    std::string other = "";
    if (c.contains("participants") && c["participants"].is_array()) {
      for (auto& p : c["participants"]) {
        if (p.is_string() && p.get<std::string>() != rollNo) {
          other = p.get<std::string>();
          break;
        }
      }
    }

    out.push_back(json{
      {"chatId", c.value("chatId","")},
      {"withRoll", other},
      {"lastMessage", c.value("lastMessage","")},
      {"updatedAt", c.contains("updatedAt") ? c["updatedAt"] : json{}}
    });
  }

  LOGI("get_chat_list rollNo=" << rollNo << " chats=" << out.size());
  return json{{"status","success"},{"chats", out}};
}