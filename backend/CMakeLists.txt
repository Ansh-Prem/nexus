cmake_minimum_required(VERSION 3.16)
project(nexus_backend LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Boost REQUIRED COMPONENTS system thread)
find_package(OpenSSL REQUIRED)
find_package(PkgConfig REQUIRED)

pkg_check_modules(MONGOCXX REQUIRED IMPORTED_TARGET libmongocxx)
pkg_check_modules(BSONCXX REQUIRED IMPORTED_TARGET libbsoncxx)

add_executable(nexus
  src/main.cpp

  src/server/http_server.cpp
  src/server/router.cpp

  src/handlers/user_handlers.cpp
  src/handlers/auth_handlers.cpp
  src/handlers/chat_handlers.cpp

  src/db/mongo.cpp

  src/util/crypto.cpp
  src/util/jwt.cpp
  src/util/time.cpp
)

target_include_directories(nexus PRIVATE
  src
  third_party
  ${Boost_INCLUDE_DIRS}
  ${OPENSSL_INCLUDE_DIR}
  ${MONGOCXX_INCLUDE_DIRS}
  ${BSONCXX_INCLUDE_DIRS}
)

target_compile_options(nexus PRIVATE
  ${MONGOCXX_CFLAGS_OTHER}
  ${BSONCXX_CFLAGS_OTHER}
)

target_link_libraries(nexus PRIVATE
  Boost::system
  Boost::thread
  OpenSSL::SSL
  OpenSSL::Crypto
  PkgConfig::MONGOCXX
  PkgConfig::BSONCXX
)

if (MSVC)
  target_compile_options(nexus PRIVATE /W4)
else()
  target_compile_options(nexus PRIVATE -Wall -Wextra -Wpedantic)
endif()