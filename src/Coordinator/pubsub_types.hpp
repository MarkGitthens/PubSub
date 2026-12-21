#pragma once

#include <cstdint>
#include <set>
#include <string>

namespace DriftPubSub {

using id_type = std::uint32_t;
using msg_type = std::uint32_t;

// TODO: for simplicity currently not enforcing max sizes

// inline constexpr std::size_t MAX_PUBLISHED_MSGS = 32;
// inline constexpr std::size_t MAX_SUBSCRIBED_MSGS = 64;

struct publisher_db_t {
  id_type u_id = 0;
  std::string pub_name = "Default publisher";
  std::set<msg_type> publish_msgs;
};

struct subscriber_db_t {
  id_type u_id = 0;
  std::string sub_name = "Default subscriber";
  std::set<msg_type> subscribed_msgs;
};

// The msg and its associated subscribers
struct pub_sub_db_t {
  msg_type msg_id = 0;

  std::set<id_type> registered_subscribers;
};

enum broker_msg_type {
  SUB_TO_BROKER,
  BROKER_TO_SUB,
  PUB_TO_BROKER,
  BROKER_TO_PUB
};

enum sub_broker_msg_type {
  HEARTBEAT,
  PUB_REGISTER,
  PUB_UNREGISTER,
  PUB_MSG_ADD,
  PUB_MSG_REMOVE,
  SUB_REGISTER,
  SUB_UNREGISTER,
  SUB_MSG_ADD,
  SUB_MSG_REMOVE,
  DATA_MSG //Core message type that carries actual specific pub/sub message data
};

enum broker_msg_priority {
  MSG_LOW,
  MSG_MEDIUM,
  MSG_HIGH,
  MSG_MAX
};

struct broker_msg_header_t {
  broker_msg_type broker_msg_type;
  sub_broker_msg_type broker_sub_msg_type;
  msg_type msg_code = 0; //Default to 0 when we are sending broker msgs
  
  union {
    id_type pub_id;
    id_type sub_id;
  } id;

  broker_msg_priority priority;
};

struct broker_message_t {
  broker_msg_header_t header;
  
  //Data buffer follows a TLV design
  std::uint16_t data_buffer_size;
  char8_t data[255];
};
} // namespace DriftPubSub
