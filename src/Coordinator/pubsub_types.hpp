#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace DriftPubSub {

using id_type = std::uint32_t;
using msg_type = std::uint32_t;

inline constexpr std::size_t MAX_PUBLISHED_MSGS = 32;
inline constexpr std::size_t MAX_SUBSCRIBED_MSGS = 64;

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
  std::vector<msg_type> publish_msgs;
};

struct subscriber_db_t {
  id_type u_id = 0;
  std::string sub_name = "Default subscriber";
  std::vector<msg_type> subscribed_msgs;
};

// The msg and its associated subscribers
struct pub_sub_db_t {
  msg_type msg_id = 0;

  std::vector<id_type> registered_subscribers;
};

} // namespace DriftPubSub
