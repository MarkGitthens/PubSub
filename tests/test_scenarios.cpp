// Scenario tests: each block sets up one situation and checks that the
// subscriber_db and pub_sub_db maps stay in sync afterwards.

#include "Coordinator/brokerDB.hpp"
#include "test_check.hpp"

using namespace DriftPubSub;

int main() {
  {
    BrokerDB db;
    auto s = db.subscriber_register("s", {42});
    (void)db.pub_sub_create(42);
    db.subscriber_unregister(s.u_id);
    CHECK(db.pub_sub_get(42) && db.pub_sub_get(42)->registered_subscribers.empty(),
          "register before msg exists, then unregister");
  }
  {
    BrokerDB db;
    (void)db.pub_sub_create(42);
    (void)db.pub_sub_add_subscriber(42, 999);
    db.pub_sub_delete(42);
    CHECK(!db.pub_sub_get(42), "delete msg after adding unknown subscriber");
  }
  {
    BrokerDB db;
    (void)db.pub_sub_create(42);
    auto s = db.subscriber_register("s", {});
    (void)db.pub_sub_add_subscriber(42, s.u_id);
    db.pub_sub_delete(42);
    CHECK(!db.pub_sub_get(42), "add subscriber via pub_sub, then delete msg");
  }
  {
    BrokerDB db;
    (void)db.pub_sub_create(42);
    auto s = db.subscriber_register("s", {42});
    db.pub_sub_delete(42);
    CHECK(!db.subscriber_get(s.u_id)->subscribed_msgs.contains(42),
          "pub_sub_delete removes msg from subscriber");
  }
  {
    BrokerDB db;
    (void)db.subscriber_register("s", {42});
    CHECK(db.pub_sub_get(42) && db.pub_sub_get(42)->msg_id == 42,
          "subscriber_register auto-created entry has msg_id set");
  }
  {
    BrokerDB db;
    (void)db.pub_sub_create(42);
    auto s = db.subscriber_register("s", {42});
    db.subscriber_unsubscribe_msg(s.u_id, 42);
    CHECK(!db.pub_sub_get(42)->registered_subscribers.contains(s.u_id),
          "unsubscribe removes subscriber from routing");
  }
  {
    BrokerDB db;
    auto s = db.subscriber_register("s", {});
    db.subscriber_subscribe_msg(s.u_id, 42);
    CHECK(db.pub_sub_get(42) &&
              db.pub_sub_get(42)->registered_subscribers.contains(s.u_id),
          "subscribe to not-yet-created msg is routed");
  }
  {
    BrokerDB db;
    auto s = db.subscriber_register("s", {});
    db.subscriber_subscribe_msg(s.u_id, 42);
    CHECK(db.pub_sub_get(42) && db.pub_sub_get(42)->msg_id == 42,
          "subscriber_subscribe_msg auto-created entry has msg_id set");
  }
  {
    BrokerDB db;
    (void)db.pub_sub_create(42);
    auto s = db.subscriber_register("s", {});
    (void)db.pub_sub_add_subscriber(42, s.u_id);
    CHECK(db.subscriber_get(s.u_id)->subscribed_msgs.contains(42),
          "pub_sub_add_subscriber updates subscriber side");
  }
  {
    BrokerDB db;
    (void)db.pub_sub_create(42);
    CHECK(!db.pub_sub_create(42).has_value(),
          "pub_sub_create reports existing msg");
  }
  {
    BrokerDB db;
    (void)db.pub_sub_create(42);
    const bool added = db.pub_sub_add_subscriber(42, 999);
    CHECK(!added && db.pub_sub_get(42)->registered_subscribers.empty(),
          "pub_sub_add_subscriber with unknown subscriber leaves routing clean");
  }
  {
    BrokerDB db;
    (void)db.pub_sub_create(42);
    auto s = db.subscriber_register("s", {42});
    db.pub_sub_remove_subscriber(42, s.u_id);
    CHECK(!db.subscriber_get(s.u_id)->subscribed_msgs.contains(42) &&
              db.pub_sub_get(42)->registered_subscribers.empty(),
          "pub_sub_remove_subscriber updates both sides");
  }

  return test_result();
}
