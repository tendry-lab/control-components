idf_component_register(
    SRCS
    "test_crc_ops.cpp"
    "test_string_ops.cpp"
    "test_time_ops.cpp"
    "test_uri_ops.cpp"
    "test_storage_ops.cpp"
    "test_scheduler_ops.cpp"
    "test_byte_ops.cpp"

    "target_esp32/test_task_ops.cpp"

    REQUIRES
    "unity"
    "ocs_algo"
    "ocs_core"
    "ocs_scheduler"
    "ocs_system"
    "ocs_test"
)
