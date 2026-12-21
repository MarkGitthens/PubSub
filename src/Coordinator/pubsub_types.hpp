#pragma once

#include <cstdint>
#include <string>
#include <set>

namespace DriftPubSub {

using id_type = std::uint32_t;
using msg_type = std::uint32_t;

//TODO: for simplicity currently not enforcing max sizes

//inline constexpr std::size_t MAX_PUBLISHED_MSGS = 32;
//inline constexpr std::size_t MAX_SUBSCRIBED_MSGS = 64;

enum ReservedMsgIds {
  HEARTBEAT = 0,
  REGISTER,
  UNREGISTER,
  SUBSCRIBE,
  UNSUBSCRIBE
};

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

} // namespace DriftPubSub
