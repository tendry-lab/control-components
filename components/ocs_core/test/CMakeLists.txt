idf_component_register(
    SRCS
    "test_static_mutex.cpp"
    "test_version.cpp"
    "test_version_to_str.cpp"
    "test_cond.cpp"
    "test_rate_limiter.cpp"
    "test_stream_transceiver.cpp"
    "test_byte_writer.cpp"
    "test_byte_reader.cpp"
    "test_byte_stream_reader.cpp"
    "test_byte_transceiver.cpp"
    "test_func_value_monitor.cpp"

    REQUIRES
    "unity"
    "ocs_core"
)
