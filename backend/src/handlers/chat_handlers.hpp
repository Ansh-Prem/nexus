#pragma once
#include "server/router.hpp"
#include "db/mongo.hpp"
#include "server/ws_hub.hpp"
#include <string>

// Registers chat routes (JWT protected):
// - POST /start-chat
// - POST /send-message (also WS push)
// - GET /messages/*
// - GET /chat-list/*
void register_chat_routes(Router& r, Mongo& mongo, const std::string& jwt_secret, WsHub& hub);