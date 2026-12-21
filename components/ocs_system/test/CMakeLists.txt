idf_component_register(
    SRCS
    "test_fanout_suspender.cpp"
    "test_heap_arena.cpp"

    "target_esp32/test_rt_delayer.cpp"
    "target_esp32/test_high_resolution_timer.cpp"
    "target_esp32/test_partition.cpp"

    REQUIRES
    "unity"
    "ocs_system"
)
