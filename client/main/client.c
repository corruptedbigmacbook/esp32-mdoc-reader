
#include <stdio.h>
#include "usb_comm.h"
#include "nimble_ble.h"
#include "freertos/queue.h"

void app_main(void)
{
      /* start and config usb communication parsing*/
    start_usb_communication();
    
    /* start and config nimble ble */
    start_nimble_ble();
}
