#pragma once

#include "db/mongo.hpp"
#include "server/router.hpp"

// Registers:
//   GET /user/{rollNo}
// PUBLIC endpoint: returns safe profile fields only (no password).
void register_user_routes(Router& r, Mongo& mongo);