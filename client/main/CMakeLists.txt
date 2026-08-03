idf_component_register(
    SRCS "client.c"                                                                 
    "$ENV{IDF_PATH}/examples/bluetooth/nimble/common/nimble_central_utils/peer.c"   
    "$ENV{IDF_PATH}/examples/bluetooth/nimble/common/nimble_central_utils/misc.c"     
    INCLUDE_DIRS "."                                                                   
      "$ENV{IDF_PATH}/examples/bluetooth/nimble/common/nimble_central_utils"    
      REQUIRES bt nvs_flash                                                              
)
