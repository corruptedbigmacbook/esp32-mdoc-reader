idf_component_register(
    SRCS "nimble_ble.c"
    "$ENV{IDF_PATH}/examples/bluetooth/nimble/common/nimble_central_utils/peer.c"
    "$ENV{IDF_PATH}/examples/bluetooth/nimble/common/nimble_central_utils/misc.c"
    INCLUDE_DIRS "."
    "$ENV{IDF_PATH}/examples/bluetooth/nimble/common/nimble_central_utils"
    REQUIRES bt nvs_flash usb_comm esp_driver_usb_serial_jtag
)
