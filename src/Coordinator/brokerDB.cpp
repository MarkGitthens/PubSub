#include "brokerDB.hpp"

//Set-up global maps for our core pubsub DB types
std::unordered_map<id_type, publisher_db_t> publisher_db;
std::unordered_map<id_type, subscriber_db_t> subscriber_db;
std::unordered_map<id_type, pub_sub_db_t> pub_sub_db;