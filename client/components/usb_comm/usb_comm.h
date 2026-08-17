#pragma once


#ifdef __cplusplus
extern "C" {
#endif


#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include "freertos/FreeRTOS.h"   
#include "freertos/task.h"        i
#include "freertos/queue.h"


#include "host/ble_uuid.h"




	
//queue
extern QueueHandle_t config_queue;

//enumns and struct
// config_msg.h(shared types)
typedef enum {
    CONFIG_NEW_UUID,
    } config_msg_type_t;

typedef struct {
    config_msg_type_t type;
    ble_uuid_any_t uuid;
    } config_msg_t;



// Exposing  all three operations
const ble_uuid_any_t* get_stored_uuid(void);

void set_stored_uuid(const ble_uuid_any_t *uuid);

void reset_stored_uuid(void);



//Main function to usb task and intialise command parsing.
void start_usb_communication();
#ifdef __cplusplus
}
#endif
