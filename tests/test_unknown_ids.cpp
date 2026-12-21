// Calls every operation with IDs that don't exist (these used to crash), then
// checks a basic publisher register/add/remove round trip.

#include "Coordinator/brokerDB.hpp"
#include "test_check.hpp"

using namespace DriftPubSub;

int main() {
  {
    BrokerDB db;
    db.publisher_add_msg(999, 1);
    db.publisher_remove_msg(999, 1);
    db.publisher_unregister(999);
    db.subscriber_subscribe_msg(999, 1);
    db.subscriber_unsubscribe_msg(999, 1);
    db.subscriber_unregister(999);
    db.pub_sub_remove_subscriber(42, 999);
    db.pub_sub_delete(42);
    const bool added = db.pub_sub_add_subscriber(42, 999);

    CHECK(!added, "pub_sub_add_subscriber on empty db returns false");
    CHECK(!db.publisher_get(999) && !db.subscriber_get(999) &&
              !db.pub_sub_get(42) && !db.pub_sub_get(1),
          "operations on unknown ids leave db empty");
  }
  {
    BrokerDB db;
    auto p = db.publisher_register("p", {1});
    db.publisher_add_msg(p.u_id, 2);
    db.publisher_remove_msg(p.u_id, 1);
    CHECK(db.publisher_get(p.u_id) &&
              db.publisher_get(p.u_id)->publish_msgs == std::set<msg_type>{2},
          "publisher register/add/remove round trip");
    db.publisher_unregister(p.u_id);
    CHECK(!db.publisher_get(p.u_id), "publisher_unregister removes entry");
  }

  return test_result();
}
