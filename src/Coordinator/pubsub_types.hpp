#pragma once

#include <vector>
#include <string>
#include <unordered_map>
#include <cstring>
#include <memory>

namespace DriftPubSub {
    using std::memset;
    using std::string;
    using std::vector;
    using std::unordered_map;
    using std::shared_ptr;

    typedef unsigned int id_type;
    typedef unsigned int msg_type;
    const short MAX_PUBLISHED_MSGS = 32;
    const short MAX_SUBSCRIBED_MSGS = 64;


    enum ReservedMsgIds {
        HEARTBEAT = 0,
        REGISTER,
        UNREGISTER,
        SUBSCRIBE,
        UNSUBSCRIBE
    };

    struct publisher_db_t {
        id_type u_id = 0;
        string pub_name = "Default publisher";
        vector<msg_type> publish_msgs;
    };

    struct subscriber_db_t {
        id_type  u_id;
        string sub_name = "Default subscriber";
        vector<msg_type> subscribed_msgs;
    };

    //The msg and its associated subscribers
    struct pub_sub_db_t {
        msg_type msg_id = 0;

        vector<shared_ptr<subscriber_db_t>> registered_subscribers;
    };
}
