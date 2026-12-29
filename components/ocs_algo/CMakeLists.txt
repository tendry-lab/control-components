idf_component_register(
    SRCS
    "crc_ops.cpp"
    "math_ops.cpp"
    "bit_ops.cpp"
    "string_ops.cpp"
    "uri_ops.cpp"
    "storage_ops.cpp"
    "time_ops.cpp"
    "mdns_ops.cpp"
    "response_ops.cpp"
    "scheduler_ops.cpp"
    "byte_ops.cpp"

    "target_esp32/task_ops.cpp"

    REQUIRES
    "ocs_scheduler"
    "ocs_storage"
    "ocs_status"
    "ocs_security"
    "ocs_net"

    INCLUDE_DIRS
    ".."
)
