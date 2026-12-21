cmake_minimum_required(VERSION 3.20)

project(PubSub
    VERSION 0.1.0
    DESCRIPTION "A custom asynchronous Pub/Sub project"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Optional sanitizers, e.g. -DPUBSUB_SANITIZER=address,undefined or =thread
set(PUBSUB_SANITIZER "" CACHE STRING "Sanitizers to enable (e.g. address,undefined or thread)")
if(PUBSUB_SANITIZER AND NOT MSVC)
    add_compile_options(-fsanitize=${PUBSUB_SANITIZER} -fno-omit-frame-pointer -g)
    add_link_options(-fsanitize=${PUBSUB_SANITIZER})
endif()

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Core broker database, shared by the app and the tests
find_package(Threads REQUIRED)
add_library(brokerdb STATIC src/Coordinator/brokerDB.cpp)
target_include_directories(brokerdb PUBLIC src)
target_compile_features(brokerdb PUBLIC cxx_std_20)
target_link_libraries(brokerdb PUBLIC Threads::Threads)

add_executable(pubsub src/main.cpp)
target_link_libraries(pubsub PRIVATE brokerdb)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
