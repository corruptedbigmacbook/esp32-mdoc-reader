idf_component_register(
    SRCS "client.c"
        INCLUDE_DIRS "."
       REQUIRES  usb_comm nimble_ble
)
