#include <iostream>

#include "Common/threadpool.hpp"
#include "Coordinator/pubsub_types.hpp"
#include "Coordinator/brokerDB.hpp"
#include "Connection/UDPServer.hpp"

int main() {
  DriftPubSub::ThreadPool threadPool;
  DriftPubSub::BrokerDB brokerDB;

  //Starts our main network loop on the main thread for now
  DriftPubSub::UDPServerHandler udpServer(brokerDB, threadPool);

  udpServer.mainConnectionLoop(brokerDB,threadPool);

  //The main network thread will
  std::cout << "Hello, World!\n";
  return 0;
}
