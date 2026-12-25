#pragma once
#include <arpa/inet.h>
#include <atomic>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <stdlib.h>
#include <bits/stdc++.h>

#include "Common/threadpool.hpp"
#include "Coordinator/brokerDB.hpp"

namespace DriftPubSub {
#define MAXLINE 2048

class UDPServerHandler {
public:
  UDPServerHandler(BrokerDB &broker, ThreadPool &threadPool) {
    if ((sockfd_ = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
      perror("failed to create socket");
      exit(EXIT_FAILURE);
    }

    memset(&server_, 0, sizeof(server_));
    memset(&client_, 0, sizeof(client_));

    server_.sin_family = AF_INET;
    server_.sin_addr.s_addr = INADDR_ANY;
    server_.sin_port = htons(port_);

    if(bind(sockfd_, (const struct sockaddr *)&server_, sizeof(server_)) < 0) {
      perror("bind failed");
      exit(EXIT_FAILURE);
    }
  }

  ~UDPServerHandler() {
    close(sockfd_);
  }
  
  void mainConnectionLoop(BrokerDB &broker, ThreadPool &threadPool) {
    char in_buffer[MAXLINE];
    char out_buffer[MAXLINE];
    socklen_t len;

    while(!stop_) {
      len = sizeof(client_);
      int n = recvfrom(sockfd_, in_buffer, sizeof(in_buffer), MSG_WAITALL, (struct sockaddr*) &client_, &len);

      if(n < 2048)
        in_buffer[n] = '\0';
      else
        return; //throw away received message going outside our data length

      if(!parse_msg(in_buffer, n, out_buffer)) {
        //Failed to parse message
      }

      sendto(sockfd_, out_buffer, n, MSG_CONFIRM, (const struct sockaddr *) &client_, len);
    }
  }

private:

  bool parse_msg(char* buffer, size_t bufLen, char* outBuffer) {
    broker_message_t* brokerMsg = (broker_message_t*) buffer;

    switch(brokerMsg->header.type) {
      case SUB_TO_BROKER:
      break;
      case PUB_TO_BROKER:
      break;
      default:
      ;
      break;
    }

    return false;
  }

  bool handle_sub_to_broker(const broker_message_t* msg, size_t len, char* out) {
    return false;
  }

  bool handle_pub_to_broker(const broker_message_t* msg, size_t len, char* out) {
    return false;
  }

  int sockfd_;
  const int port_ = 40000;

  struct sockaddr_in server_, client_;

  
  std::atomic<bool> stop_ = false;

};
} // namespace DriftPubSub