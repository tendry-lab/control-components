idf_component_register(
    SRCS
    "static_mutex.cpp"
    "basic_static_recursive_mutex.cpp"
    "static_recursive_mutex.cpp"
    "static_event_group.cpp"
    "cond.cpp"
    "lock_guard.cpp"
    "version.cpp"
    "version_to_str.cpp"
    "future.cpp"
    "rate_limiter.cpp"
    "file_stream_reader.cpp"
    "stream_transceiver.cpp"
    "byte_writer.cpp"
    "byte_reader.cpp"
    "byte_stream_reader.cpp"

    REQUIRES
    "json"
    "freertos"

    INCLUDE_DIRS
    ".."
)
