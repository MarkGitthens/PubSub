#include "brokerDB.hpp"

//Set-up global maps for our core pubsub DB types
unordered_map<id_type, shared_ptr<publisher_db_t*>> publisher_db;
unordered_map<id_type, shared_ptr<subscriber_db_t*>> subscriber_db;
unordered_map<id_type, shared_ptr<pub_sub_db_t*>> pub_sub_db;