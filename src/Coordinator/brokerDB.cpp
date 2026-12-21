#include "brokerDB.hpp"

#include <mutex>

namespace DriftPubSub {

// ---------------------------------------------------------------------------
// Publisher operations
// ---------------------------------------------------------------------------

publisher_db_t BrokerDB::publisher_register(std::string name,
                                            std::set<msg_type> msgs) {
  std::unique_lock lock(mutex_);

  publisher_db_t entry;
  entry.pub_name = std::move(name);
  entry.u_id = next_id_++;
  entry.publish_msgs = std::move(msgs);

  publisher_db.insert_or_assign(entry.u_id, entry);
  return entry;
}

void BrokerDB::publisher_unregister(id_type pubId) {
  std::unique_lock lock(mutex_);

  publisher_db.erase(pubId);
}

std::optional<publisher_db_t> BrokerDB::publisher_get(id_type pubId) const {
  std::shared_lock lock(mutex_);

  auto pub_entry = publisher_db.find(pubId);

  if (pub_entry == publisher_db.end())
    return std::nullopt;
  return pub_entry->second;
}

void BrokerDB::publisher_add_msg(id_type pubId, msg_type msg) {
  std::unique_lock lock(mutex_);

  auto pub_entry = publisher_db.find(pubId);

  if (pub_entry == publisher_db.end())
    return;

  pub_entry->second.publish_msgs.emplace(msg);
}

void BrokerDB::publisher_remove_msg(id_type pubId, msg_type msg) {
  std::unique_lock lock(mutex_);

  auto pub_entry = publisher_db.find(pubId);

  if (pub_entry == publisher_db.end())
    return;

  pub_entry->second.publish_msgs.erase(msg);

}

// ---------------------------------------------------------------------------
// Subscriber operations
// ---------------------------------------------------------------------------

subscriber_db_t BrokerDB::subscriber_register(std::string name,
                                              std::set<msg_type> msgs) {
  std::unique_lock lock(mutex_);

  subscriber_db_t entry;
  entry.sub_name = std::move(name);
  entry.u_id = next_id_++;
  entry.subscribed_msgs = std::move(msgs);

  for (const auto i : entry.subscribed_msgs) {
    auto res = pub_sub_db.try_emplace(i, pub_sub_db_t{.msg_id = i});
    res.first->second.registered_subscribers.emplace(entry.u_id);
  }

  subscriber_db.insert_or_assign(entry.u_id, entry);
  return entry;
}

void BrokerDB::subscriber_unregister(id_type subId) {
  std::unique_lock lock(mutex_);

  auto entry = subscriber_db.find(subId);
  if (entry != subscriber_db.end()) {

    // ensure that we remove subscribers from all of its pub_sub_db entries
    for (auto msg : entry->second.subscribed_msgs) {
      auto pub_sub_entry = pub_sub_db.find(msg);
      if (pub_sub_entry != pub_sub_db.end())
        pub_sub_entry->second.registered_subscribers.erase(subId);
    }
  }
  subscriber_db.erase(subId);
}

std::optional<subscriber_db_t> BrokerDB::subscriber_get(id_type subId) const {
  std::shared_lock lock(mutex_);

  auto sub_entry = subscriber_db.find(subId);
  
  if(sub_entry == subscriber_db.end())
    return std::nullopt;
  return sub_entry->second;
}

void BrokerDB::subscriber_subscribe_msg(id_type subId, msg_type msg) {
  std::unique_lock lock(mutex_);

  auto sub_entry = subscriber_db.find(subId);

  if(sub_entry == subscriber_db.end())
    return;

  sub_entry->second.subscribed_msgs.emplace(msg);

  auto [it, inserted] =
      pub_sub_db.try_emplace(msg, pub_sub_db_t{.msg_id = msg});
  it->second.registered_subscribers.emplace(subId);
}

void BrokerDB::subscriber_unsubscribe_msg(id_type subId, msg_type msg) {
  std::unique_lock lock(mutex_);

  auto sub_entry = subscriber_db.find(subId);

  if (sub_entry == subscriber_db.end())
    return;

  auto pub_entry = pub_sub_db.find(msg);
  if (pub_entry != pub_sub_db.end())
    pub_entry->second.registered_subscribers.erase(subId);

  sub_entry->second.subscribed_msgs.erase(msg);
  
}

// ---------------------------------------------------------------------------
// Pub/Sub (msg -> subscribers) operations
// ---------------------------------------------------------------------------

// Creates and inserts a new pub_sub_db entry if none exists. Returns nullopt
// otherwise
std::optional<pub_sub_db_t> BrokerDB::pub_sub_create(msg_type msgId) {
  std::unique_lock lock(mutex_);

  pub_sub_db_t entry;
  entry.msg_id = msgId;

  auto [it, inserted] = pub_sub_db.try_emplace(entry.msg_id, entry);
  if (!inserted) {
    return std::nullopt;
  }
  return it->second;
}

void BrokerDB::pub_sub_delete(msg_type msgId) {
  std::unique_lock lock(mutex_);

  auto entry = pub_sub_db.find(msgId);
  if (entry != pub_sub_db.end()) {
    for (const auto &it : entry->second.registered_subscribers) {
      auto subs_test = subscriber_db.find(it);
      if (subs_test == subscriber_db.end())
        continue;

      auto &subs_entry = subs_test->second.subscribed_msgs;
      subs_entry.erase(msgId);
    }
  }

  pub_sub_db.erase(msgId);
}

std::optional<pub_sub_db_t> BrokerDB::pub_sub_get(msg_type msgId) const {
  std::shared_lock lock(mutex_);

  auto pub_entry = pub_sub_db.find(msgId);

  if (pub_entry == pub_sub_db.end())
    return std::nullopt;

  return pub_entry->second;
}

bool BrokerDB::pub_sub_add_subscriber(msg_type msgId, id_type subId) {
  std::unique_lock lock(mutex_);

  auto pub_entry = pub_sub_db.find(msgId);
  auto sub_entry = subscriber_db.find(subId);

  if (sub_entry == subscriber_db.end() || pub_entry == pub_sub_db.end())
    return false;

  sub_entry->second.subscribed_msgs.insert(msgId);
  pub_entry->second.registered_subscribers.insert(subId);
  return true;
}

void BrokerDB::pub_sub_remove_subscriber(msg_type msgId, id_type subId) {
  std::unique_lock lock(mutex_);

  auto pub_entry = pub_sub_db.find(msgId);
  if (pub_entry != pub_sub_db.end()) {
    pub_entry->second.registered_subscribers.erase(subId);
  }

  auto sub_entry = subscriber_db.find(subId);
  if (sub_entry != subscriber_db.end()) {
    sub_entry->second.subscribed_msgs.erase(msgId);
  }
}

} // namespace DriftPubSub
