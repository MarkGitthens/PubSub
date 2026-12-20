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
            bool publisher_unregister(id_type pubId);
            publisher_db_t* publisher_get(id_type pubId);
            bool publisher_add_msg(id_type pubId, msg_type msg);
            bool publisher_remove_msg(id_type pubId, msg_type msg);

            /*
                Register a new publisher the the publisher_db map given a name and list of msgs
                it will publish 
            */
            subscriber_db_t* subscriber_register(std::string name, std::vector<msg_type> msgs);
            bool subscriber_unregister(id_type pubId);
            subscriber_db_t* subscriber_get(id_type pubId);
            bool subscriber_add_msg(id_type subId, msg_type msg);
            bool subscriber_remove_msg(id_type subId, msg_type msg);

        private:


    };
}

