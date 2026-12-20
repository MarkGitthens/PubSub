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

add_executable(pubsub src/main.cpp src/Coordinator/brokerDB.cpp)
target_include_directories(pubsub PRIVATE src)
target_compile_features(pubsub PRIVATE cxx_std_20)

if(MSVC)
    target_compile_options(pubsub PRIVATE /W4)
else()
    target_compile_options(pubsub PRIVATE -Wall -Wextra -Wpedantic)
endif()
