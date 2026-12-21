# PubSub
A custom asynchronous Pub/Sub project

## Building

Requires CMake 3.20+ and a C++20 compiler.

```sh
cmake -S . -B build
cmake --build build
./build/pubsub
```
## Testing
Running CTest suite
```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Sanitized builds
```sh
cmake -S . -B build-asan -DPUBSUB_SANITIZER=address,undefined
cmake -S . -B build-tsan -DPUBSUB_SANITIZER=thread
./build-asan/pubsub
./build-tsan/pubsub
```