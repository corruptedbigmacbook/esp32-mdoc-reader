idf_component_register(
    SRCS "usb_comm.c"
    INCLUDE_DIRS "."
   REQUIRES esp_driver_usb_serial_jtag
    PRIV_REQUIRES bt  console freertos freertos_plus_cli )
# Workaround for linker circular dependency issues
set_property(TARGET ${COMPONENT_LIB} APPEND PROPERTY LINK_INTERFACE_MULTIPLICITY 3)
