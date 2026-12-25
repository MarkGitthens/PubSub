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

  std::cout << "Quitting Pub/Sub Broker server" << std::endl;

  return 0;
}
