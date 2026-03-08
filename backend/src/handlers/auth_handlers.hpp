#pragma once
#include "server/router.hpp"
#include "db/mongo.hpp"
#include <string>

// Registers routes:
// - POST /register
// - POST /login (returns JWT)
// - GET /health
void register_auth_routes(Router& r, Mongo& mongo, const std::string& jwt_secret);