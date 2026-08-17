
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/usb_serial_jtag.h"
#include "esp_log.h"
#include "FreeRTOS_CLI.h"
#include "host/ble_uuid.h"
#include "usb_comm.h"
#define BUF_SIZE (1024)
#define cmdMAX_INPUT_SIZE   80
#define cmdMAX_OUTPUT_SIZE  1024

//queue 
QueueHandle_t config_queue = NULL;

// A global variable to store the received SERVICE UUID
static ble_uuid_any_t stored_uuid ;


bool uuid_is_set = false;

//get
const ble_uuid_any_t* get_stored_uuid(void)
{
    if (!uuid_is_set) {
        return NULL;
    }
    return &stored_uuid;
}

// SET
void set_stored_uuid(const ble_uuid_any_t *new_uuid)
{
    memcpy(&stored_uuid, new_uuid, sizeof(ble_uuid_any_t));
    uuid_is_set = true; 
// Building  the message
	config_msg_t msg;
	msg.type = CONFIG_NEW_UUID;
	memcpy(&msg.uuid, new_uuid, sizeof(ble_uuid_any_t));
	 ESP_LOGI("USB_RX", "Sending UUID to config queue");
	if (xQueueSend(config_queue, &msg, portMAX_DELAY) == pdTRUE) {
        ESP_LOGI("USB_RX", "UUID queued successfully");
    } else {
        ESP_LOGE("USB_RX", "Failed to queue UUID");
    }
    }

// RESET
void reset_stored_uuid(void)
{
    memset(&stored_uuid, 0x00, sizeof(ble_uuid_any_t));
    
}


// handler function to parse uuid 
static bool parse_uuid_string(const char *uuid_str, ble_uuid_any_t *out_uuid)
{
    // Must be 36 chars: "6e400001-b5a3-f393-e0a9-e50e24dcca9e"
    if (strlen(uuid_str) != 36) {
        return false;
    }

    out_uuid->u.type = BLE_UUID_TYPE_128;
    int n = 0;

    for (int i = 0; i < 36;) {
        // Skip dashes
        if (uuid_str[i] == '-') {
            i++;
            continue;
        }

        uint8_t MSB = uuid_str[i];
        uint8_t LSB = uuid_str[i + 1];

        // Convert ASCII hex chars to numeric values
        if (MSB > '9') MSB -= 7;
        if (LSB > '9') LSB -= 7;

        // Store in reverse order (little-endian) as NimBLE expects
        out_uuid->u128.value[15 - n++] = ((MSB & 0x0F) << 4) | (LSB & 0x0F);
        i += 2;
    }

    return true;
}
//HANDLER FUNTION TO PROCESS SERVICE UUID
static BaseType_t prvSetUUIDCommand(char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString)
{
    const char *pcUUID;
    BaseType_t xUUIDLength;

    // Clear the output buffer
    memset(pcWriteBuffer, 0x00, xWriteBufferLen);

    // Extract the first parameter (the UUID value sent from C#)
    pcUUID = FreeRTOS_CLIGetParameter(
        pcCommandString,   // The full command string e.g. "set_uuid 0x2800"
        1,                 // We want the 1st parameter after the command name
        &xUUIDLength       // The length of the parameter will be stored here
    );
 
    if (pcUUID == NULL) {
        sprintf(pcWriteBuffer, "No UUID provided\r\n");
        return pdFALSE;
    }

    
// Null-terminate the parameter since FreeRTOS_CLIGetParameter does not
    char uuid_buf[37];
    memset(uuid_buf, 0, sizeof(uuid_buf));
    memcpy(uuid_buf, pcUUID, xUUIDLength);

    ble_uuid_any_t new_uuid;
    if (!parse_uuid_string(uuid_buf, &new_uuid)) {
        snprintf(pcWriteBuffer, xWriteBufferLen, "Invalid UUID format\r\n");
        return pdFALSE;
    }


// Declaring  a buffer to hold the UUID string
char uuid_str[BLE_UUID_STR_LEN];
  // Storing using the setter 
    set_stored_uuid(&new_uuid);


// Convert the UUID to a string first
ble_uuid_to_str( &new_uuid.u,uuid_str);

    
    
    /* Log message sent back to c# to show uuid jas succsufly been parsed and stored */
	snprintf(pcWriteBuffer, xWriteBufferLen, "UUID_SET_OK\r\n");

    ESP_LOGI("LOG","LOG COMMAD SENT TO PCWRITEBUFFER");
    // Send bytes to the host
	usb_serial_jtag_write_bytes(pcWriteBuffer, strlen(pcWriteBuffer), portMAX_DELAY);

	// wait until all data is sent
	usb_serial_jtag_wait_tx_done(portMAX_DELAY);


    return pdFALSE;
}


//command structure
static const CLI_Command_Definition_t xSetServiceUUIDCommand = {
    "set_uuid",                          // command name typed by the user
    "set_uuid <uuid>: Store a UUID\r\n", // Help text shown when "help" is typed
    prvSetUUIDCommand,                   // The handler function to call
    1                                    // Expects exactly 1 parameter
};

//registering command 
void vRegisterCLICommands(void)
{
    
   

    // set service command
    FreeRTOS_CLIRegisterCommand(&xSetServiceUUIDCommand);

}

//COOMAD PARSER 
void Command_Parse(char* Cmd)
{

    ESP_LOGI("command_parser","thread made into command parser");
    size_t lBytes = strlen(Cmd);
    size_t lByte = 0;
    char cInChar;
    static char cInputString[cmdMAX_INPUT_SIZE];
    static char cOutputString[cmdMAX_OUTPUT_SIZE];
    static int cInputIndex = 0;
    BaseType_t xMoreDataToFollow;

    while (lByte < lBytes) {
        cInChar = Cmd[lByte];
        lByte++;

        // Newline characters denote the end of a command string
        if (cInChar == '\n') {
            do {
                // Pass the string (e.g. "set_uuid 0x2800") to FreeRTOS+CLI
                xMoreDataToFollow = FreeRTOS_CLIProcessCommand(cInputString, cOutputString, cmdMAX_OUTPUT_SIZE);
                // cOutputString will contain the response of your registered function
            } while (xMoreDataToFollow != pdFALSE);

            // Reset buffer for the next command
            cInputIndex = 0;
            memset(cInputString, 0x00, cmdMAX_INPUT_SIZE);
        } else {
            if (cInChar != '\r' && cInputIndex < cmdMAX_INPUT_SIZE) {
                cInputString[cInputIndex] = cInChar;
                cInputIndex++;
            }
        }
    
       
    
    }
}
static void usb_rx_task(void *arg)
{
    // USB Serial JTAG driver config 
    usb_serial_jtag_driver_config_t usb_serial_jtag_config = {
        .rx_buffer_size = BUF_SIZE,
        .tx_buffer_size = BUF_SIZE,
    };

    // driver installation
    ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&usb_serial_jtag_config));
    ESP_LOGI("USB_RX", "USB Serial JTAG driver installed.");

    // Allocating  buffer to store incoming data
    uint8_t *data = (uint8_t *) malloc(BUF_SIZE);
    if (data == NULL) {
        ESP_LOGE("USB_RX", "No memory for RX buffer");
        vTaskDelete(NULL);
        return;
    }

while (1) {


	//READ BYTES 
        int len = usb_serial_jtag_read_bytes(data, BUF_SIZE - 1, portMAX_DELAY);

        if (len > 0) {
            data[len] = '\0';
            ESP_LOGI("USB_RX", "Received %d bytes: %s", len, data);
	   Command_Parse((char *)data);
	 ESP_LOGI("USB_RX", "command parse called");

        }
    }

}


void start_usb_communication()
{
    //QUEUE CONFIG 
     config_queue = xQueueCreate(10, sizeof(config_msg_t));
 // This registers all your commands with the CLI engine
    vRegisterCLICommands();
// USB communication task 
    xTaskCreate(usb_rx_task, "usb_rx_task", 4096, NULL, 10, NULL);
   
}
