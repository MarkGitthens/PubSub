set(PUBSUB_TESTS
    test_scenarios
    test_unknown_ids
    test_fuzz
)

foreach(test_name IN LISTS PUBSUB_TESTS)
    add_executable(${test_name} ${test_name}.cpp)
    target_link_libraries(${test_name} PRIVATE brokerdb)
endforeach()

add_test(NAME scenarios   COMMAND test_scenarios)
add_test(NAME unknown_ids COMMAND test_unknown_ids)
add_test(NAME fuzz        COMMAND test_fuzz)
add_test(NAME concurrent  COMMAND test_fuzz concurrent)
