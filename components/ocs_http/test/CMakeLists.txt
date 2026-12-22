idf_component_register(
    SRCS
    "target_esp32/test_server.cpp"
    "target_esp32/test_client.cpp"

    REQUIRES
    "unity"
    "ocs_http"
    "ocs_storage"
)
