#pragma once

#include <string>
#include <unordered_map>
#include <shared_mutex>
#include <optional>

#include "Coordinator/pubsub_types.hpp"

namespace DriftPubSub {

class BrokerDB {
public:
  BrokerDB() = default;

  /*
      Register a new publisher the publisher_db map given a name and list of
     msgs it will publish
  */
  [[nodiscard]] publisher_db_t publisher_register(std::string name,
                                           std::set<msg_type> msgs);
  void publisher_unregister(id_type pubId);
  [[nodiscard]] std::optional<publisher_db_t> publisher_get(id_type pubId) const;
  void publisher_add_msg(id_type pubId, msg_type msg);
  void publisher_remove_msg(id_type pubId, msg_type msg);

  /*
      Register a new subscriber the subscriber_db map given a name and list
     of msgs it will subscribe to
  */
  [[nodiscard]] subscriber_db_t subscriber_register(std::string name,
                                             std::set<msg_type> msgs);
  void subscriber_unregister(id_type subId);
  [[nodiscard]] std::optional<subscriber_db_t> subscriber_get(id_type subId) const;
  void subscriber_subscribe_msg(id_type subId, msg_type msg);
  void subscriber_unsubscribe_msg(id_type subId, msg_type msg);

  /*
      Register a new msg to the pub_sub_db map given its msg id, and manage
      the list of subscribers associated with it
  */
  [[nodiscard]] std::optional<pub_sub_db_t> pub_sub_create(msg_type msgId);
  void pub_sub_delete(msg_type msgId);
  [[nodiscard]] std::optional<pub_sub_db_t> pub_sub_get(msg_type msgId) const;
  bool pub_sub_add_subscriber(msg_type msgId, id_type subId);
  void pub_sub_remove_subscriber(msg_type msgId, id_type subId);

private:

    mutable std::shared_mutex mutex_;
    id_type next_id_ = 1;

    //Set-up maps for our core pubsub DB types
    std::unordered_map<id_type, publisher_db_t> publisher_db;
    std::unordered_map<id_type, subscriber_db_t> subscriber_db;
    std::unordered_map<msg_type, pub_sub_db_t> pub_sub_db;
};

} // namespace DriftPubSub
