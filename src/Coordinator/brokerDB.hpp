#pragma once

#include <unordered_map>
#include <string>
#include <vector>

#include "Coordinator/pubsub_types.hpp"


namespace DriftPubSub {
    class BrokerDB {
        public:
            BrokerDB() {}

            /*
                Register a new publisher the the publisher_db map given a name and list of msgs
                it will publish 
            */
            publisher_db_t* publisher_register(std::string name, std::vector<msg_type> msgs);
            void publisher_unregister(id_type pubId);
            publisher_db_t* publisher_get(id_type pubId);
            void publisher_add_msg(id_type pubId, msg_type msg);
            void publisher_remove_msg(id_type pubId, msg_type msg);

            /*
                Register a new subscriber the the subscriber_db map given a name and list of msgs
                it will publish 
            */
            subscriber_db_t* subscriber_register(std::string name, std::vector<msg_type> msgs);
            void subscriber_unregister(id_type subId);
            subscriber_db_t* subscriber_get(id_type subId);
            void subscriber_subscribe_msg(id_type subId, msg_type msg);
            void subscriber_unsubscribe_msg(id_type subId, msg_type msg);

            /*
                Register a new msg to the pub_sub_db map given its msg id, and manage
                the list of subscribers associated with it
            */
            pub_sub_db_t* pub_sub_create(msg_type msgId);
            void pub_sub_delete(msg_type msgId);
            pub_sub_db_t* pub_sub_get(msg_type msgId);
            void pub_sub_add_subscriber(msg_type msgId, id_type subId);
            
        private:


    };
}

