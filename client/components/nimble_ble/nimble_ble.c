#include "esp_log.h"
#include "nvs_flash.h"
#include <string.h>
#include <assert.h>
#include <stdint.h>
#include <stdbool.h>
#include "freertos/FreeRTOS.h" 
#include "freertos/queue.h"


/*usb communication */
#include "usb_comm.h"

/* NimBLE */
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "host/util/util.h"        
#include "services/gap/ble_svc_gap.h"
#include "modlog/modlog.h"
#include "esp_central.h"



void start_usb_communication();

/* target service UUID received from usb  */
static ble_uuid128_t my_svc_uuid;
static bool uuid_received = false;



static const char *TAG = "BLE_SCANNER";

/* forward declartaions */
static int should_connect(const struct ble_gap_disc_desc *disc);
static void connect_if_interesting(void *disc);
static void start_scan(void);


/**
 * Called when service discovery of the specified peer has completed.
 */
static void
blecent_on_disc_complete(const struct peer *peer, int status, void *arg)
{

    if (status != 0) {
        /* Service discovery failed.  Terminate the connection. */
        MODLOG_DFLT(ERROR, "Error: Service discovery failed; status=%d "
                    "conn_handle=%d\n", status, peer->conn_handle);
        ble_gap_terminate(peer->conn_handle, BLE_ERR_REM_USER_CONN_TERM);
        return;
    }

    /* Service discovery has completed successfully.  Now we have a complete
     * list of services, characteristics, and descriptors that the peer
     * supports.
     */
    MODLOG_DFLT(INFO, "Service discovery complete; status=%d "
                "conn_handle=%d\n", status, peer->conn_handle);




     /* Iterate over all discovered services */
    const struct peer_svc *svc;
    SLIST_FOREACH(svc, &peer->svcs, next) {
        char uuid_buf[BLE_UUID_STR_LEN];
	ble_uuid_to_str(&svc->svc.uuid.u, uuid_buf);

        MODLOG_DFLT(INFO, "  Service: uuid=%s start_handle=%d end_handle=%d\n",
                     uuid_buf,
                    svc->svc.start_handle,
                    svc->svc.end_handle);

        /* Iterate over all characteristics in this service */
        const struct peer_chr *chr;
        SLIST_FOREACH(chr, &svc->chrs, next) {
            MODLOG_DFLT(INFO, "    Characteristic: uuid=%s def_handle=%d val_handle=%d properties=0x%02x\n",
                        ble_uuid_to_str(&chr->chr.uuid.u, uuid_buf),
                        chr->chr.def_handle,
                        chr->chr.val_handle,
                        chr->chr.properties);

            /* Iterate over all descriptors in this characteristic */
            const struct peer_dsc *dsc;
            SLIST_FOREACH(dsc, &chr->dscs, next) {
                MODLOG_DFLT(INFO, "      Descriptor: uuid=%s handle=%d\n",
                            ble_uuid_to_str(&dsc->dsc.uuid.u, uuid_buf),
                            dsc->dsc.handle);
            }
        }
    }
    /* Now performing three GATT procedures against the peer: read,
     * write, and subscribe to notifications for the ANS service.
     
    blecent_read_write_subscribe(peer);*/
}
/* GAP event callback to process scan results */
static int gap_event_cb(struct ble_gap_event *event, void *arg)
{
	 struct ble_gap_conn_desc desc;
    struct ble_hs_adv_fields fields;
    int rc;
    
    
    switch (event->type) {
    case BLE_GAP_EVENT_DISC:
	rc = ble_hs_adv_parse_fields(&fields, event->disc.data,
                                     event->disc.length_data);
        if (rc != 0) {
            return 0;
        }

	
        // An advertisement report was received. You can parse event->disc.data here.
        ESP_LOGI(TAG, "Device discovered! Address: %02x:%02x:%02x:%02x:%02x:%02x",
                 event->disc.addr.val[5], event->disc.addr.val[4], event->disc.addr.val[3],
                 event->disc.addr.val[2], event->disc.addr.val[1], event->disc.addr.val[0]);
	
	rc = ble_hs_adv_parse_fields(&fields, event->disc.data,
                                 event->disc.length_data);
    if (rc != 0) {
        return 0;
    }

    /* --- RSSI --- */
    ESP_LOGI(TAG, "RSSI:             %d dBm", event->disc.rssi);

    /* --- Device Name --- */
    if (fields.name != NULL) {
        ESP_LOGI(TAG, "Name:             %.*s (%s)",
                 fields.name_len, fields.name,
                 fields.name_is_complete ? "complete" : "incomplete");
    }

    /* --- TX Power --- */
    if (fields.tx_pwr_lvl_is_present) {
        ESP_LOGI(TAG, "TX Power:         %d dBm", fields.tx_pwr_lvl);
    }

    /* --- Appearance --- */
    if (fields.appearance_is_present) {
        ESP_LOGI(TAG, "Appearance:       0x%04x", fields.appearance);
    }

    /* --- Advertising Flags --- */
    if (fields.flags != 0) {
        ESP_LOGI(TAG, "Flags:            0x%02x", fields.flags);
    }

   /*  --- 16-bit Service UUIDs --- 
if (fields.uuids16 != NULL) {
    char uuid_str[BLE_UUID_STR_LEN];
    int rc = ble_uuid_to_str(&fields.uuids16[i].u, uuid_str);
    for (int i = 0; i < fields.num_uuids16; i++) {
        ESP_LOGI(TAG, "UUID16[%d]:   %s",
                 i,  uuid_str);
    }
}

*/

/* --- 32-bit Service UUIDs --- 
if (fields.uuids32 != NULL) {
    char uuid_str[BLE_UUID_STR_LEN];
    int rc= ble_uuid_to_str(&fields.uuids32[i].u, uuid_str); 
    for (int i = 0; i < fields.num_uuids32; i++) {
        ESP_LOGI(TAG, "UUID32[%d]:   %s",
                 i,  uuid_str);
    }
}
*/


/* --- 128-bit Service UUIDs --- */
if (fields.uuids128 != NULL) {
    char uuid_str[BLE_UUID_STR_LEN];
   
    for (int i = 0; i < fields.num_uuids128; i++) {
ble_uuid_to_str(&fields.uuids128[i].u, uuid_str);

        ESP_LOGI(TAG, "UUID128[%d]:  %s",
                 i,  uuid_str);
    }
}
    /* --- Manufacturer Specific Data --- */
    if (fields.mfg_data != NULL) {
        ESP_LOGI(TAG, "Manufacturer Data:");
        ESP_LOG_BUFFER_HEX(TAG, fields.mfg_data, fields.mfg_data_len);
    }

    /* --- Service Data (16-bit UUID) --- */
    if (fields.svc_data_uuid16 != NULL) {
        ESP_LOGI(TAG, "Service Data:");
        ESP_LOG_BUFFER_HEX(TAG, fields.svc_data_uuid16,
                           fields.svc_data_uuid16_len);
    }

    /* --- Advertising Interval --- */
    if (fields.adv_itvl_is_present) {
        ESP_LOGI(TAG, "Adv Interval:     0x%04x", fields.adv_itvl);
    }

    /* --- URI --- */
    if (fields.uri != NULL) {
        ESP_LOGI(TAG, "URI:");
        ESP_LOG_BUFFER_HEX(TAG, fields.uri, fields.uri_len);
    }

    /* Separator to make each device easier to distinguish */
ESP_LOGI(TAG, "-----------------------------");
	/* Try to connect to the advertiser if it looks interesting. */
        connect_if_interesting(&event->disc);
    break;

        

       
    case BLE_GAP_EVENT_DISC_COMPLETE:
        ESP_LOGI(TAG, "Scan discovery complete; reason=%d", event->disc_complete.reason);
        break;
	

case BLE_GAP_EVENT_CONNECT:
        /* A new connection was established or a connection attempt failed. */
        if (event->connect.status == 0) {
            /* Connection successfully established. */
            MODLOG_DFLT(INFO, "Connection established ");

            rc = ble_gap_conn_find(event->connect.conn_handle, &desc);
            assert(rc == 0);
            print_conn_desc(&desc);
            MODLOG_DFLT(INFO, "\n");
		     /* Remember peer.*/
            rc = peer_add(event->connect.conn_handle);
            if (rc != 0) {
                MODLOG_DFLT(ERROR, "Failed to add peer; rc=%d\n", rc);
                return 0;
            }

	/* Perform service discovery */
            rc = peer_disc_all(event->connect.conn_handle,
                        blecent_on_disc_complete, NULL);
            if(rc != 0) {
                MODLOG_DFLT(ERROR, "Failed to discover services; rc=%d\n", rc);
                return 0;
            }

	
	}else {
        MODLOG_DFLT(ERROR,
                    "Connection failed; status=%d\n",
                    event->connect.status);

        /* Resume scanning after a failed connection attempt. */
        start_scan();
    }

	
	    break;


	case BLE_GAP_EVENT_DISCONNECT:
        /* Connection terminated. */
        MODLOG_DFLT(INFO, "disconnect; reason=%d ", event->disconnect.reason);
        print_conn_desc(&event->disconnect.conn);
        MODLOG_DFLT(INFO, "\n");
	/* Forget about peer. */
    peer_delete(event->disconnect.conn.conn_handle);
	// Only resume scanning if we already have a UUID
    if (uuid_received) {
        start_scan();
    }	 
    return 0;


    default:
        break;
    }
    return 0;
}


/* ble coc task */
void
ble_coc_cent_task(void *pvParameters)
{
    while (1) {
        if (coc_chan) {
            for (int i = 0; i < 5; i++) {
                blecent_l2cap_coc_send_data(coc_chan);
                vTaskDelay(500 / portTICK_PERIOD_MS);
            }
            coc_chan = NULL;
        }
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
}



/* Function to start scanning */
static void start_scan(void)
{
    uint8_t own_addr_type;
    struct ble_gap_disc_params disc_params;
    int rc;

    /* Automatically determine local address type to use */
    rc = ble_hs_id_infer_auto(0, &own_addr_type);
    if (rc != 0) {
        ESP_LOGE(TAG, "Error determining address type; rc=%d", rc);
        return;
    }

    /* Configure scan parameters */
    memset(&disc_params, 0, sizeof(disc_params));
    disc_params.filter_duplicates = 0; // 1 to  filter out repeat advertisements
    disc_params.passive = 0;           // 1 Paasive  scan (no scan requests)
    disc_params.itvl = 0;              // 0 default 
    disc_params.window = 0;            // 0 default 

    /* Start scanning indefinitely */
    rc = ble_gap_disc(own_addr_type, BLE_HS_FOREVER, &disc_params, gap_event_cb, NULL);
    if (rc != 0) {
        ESP_LOGE(TAG, "Error initiating GAP discovery procedure; rc=%d", rc);
    } else {
        ESP_LOGI(TAG, "Scan successfully started.");
    }
}

/* This function is responsible for determining whether the Central device should establish a connection with a discovered Peripheral device */
static int should_connect(const struct ble_gap_disc_desc *disc)
{
    struct ble_hs_adv_fields fields;
    int rc;
    int i;

    /* Must be a connectable advertisement */
    if (disc->event_type != BLE_HCI_ADV_RPT_EVTYPE_ADV_IND &&
            disc->event_type != BLE_HCI_ADV_RPT_EVTYPE_DIR_IND) {
        return 0;
    }

    /* Parse the advertisement data */
    rc = ble_hs_adv_parse_fields(&fields, disc->data, disc->length_data);
    if (rc != 0) {
        return 0;
    }

    /* Check if the hardcoded UUID is present */
   for (i = 0; i < fields.num_uuids128; i++) {
    if (memcmp(&fields.uuids128[i], &my_svc_uuid,
               sizeof(ble_uuid128_t)) == 0) {
        return 1; //match 
    }
}
    return 0;  /* No match */
}


/**
 * Connects to the sender of the specified advertisement of it looks
 * interesting.  A device is "interesting" if it advertises connectability and
 * support for the Alert Notification service.
 */

static void connect_if_interesting(void *disc)
{
    uint8_t own_addr_type;
    int rc;
    ble_addr_t *addr;

    if (!should_connect((struct ble_gap_disc_desc *)disc)) {
        return;  /* Not our target device, ignore */
    }

    /* Stop scanning before connecting */
    rc = ble_gap_disc_cancel();
    if (rc != 0) {
        MODLOG_DFLT(DEBUG, "Failed to cancel scan; rc=%d\n", rc);
        return;
    }

    rc = ble_hs_id_infer_auto(0, &own_addr_type);
    addr = &((struct ble_gap_disc_desc *)disc)->addr;

    /* Store the address here if needed 
    memcpy(&stored_addr, addr, sizeof(ble_addr_t));
*/
    /* Connect */
    rc = ble_gap_connect(own_addr_type, addr, 30000, NULL,
                         gap_event_cb, NULL);

   if (rc != 0) {
    MODLOG_DFLT(ERROR, "Error: Failed to connect; rc=%d\n", rc);
    return;
}
}



/* Callback triggered when the host and controller are synced */
static void on_sync(void)
{
    int rc = ble_hs_util_ensure_addr(0);
    assert(rc == 0);

    }
/* Taks to recieve and update parameters based on  usb commands sent from c# application*/ 
void ble_config_task(void *param)
{
    config_msg_t msg;
    // Set the UUID type to 128-bit
        my_svc_uuid.u.type = BLE_UUID_TYPE_128;

          // Waiting for first UUID - nothing starts until this arrives
    ESP_LOGI(TAG, "Waiting for UUID from usb coomunication...");
    BaseType_t xResult;
    xResult = xQueueReceive(config_queue, &msg, portMAX_DELAY);
	if(xResult == pdTRUE){
		ESP_LOGI(TAG, "Received config message, type=%d", msg.type);

    ESP_LOG_BUFFER_HEX(TAG,
                       msg.uuid.u128.value,
                       16);
	}
	// update stored uuid and start scan
		memcpy(my_svc_uuid.value, msg.uuid.u128.value, 16);

    uuid_received= true;
    	start_scan();

    while (1) {
        // Block here waiting for new config from USB parser
        if (xQueueReceive(config_queue, &msg, portMAX_DELAY) == pdTRUE) {
            switch (msg.type) {
                case CONFIG_NEW_UUID:
                    // stoping discovery
                    ble_gap_disc_cancel();
                    // update stored uuid and restart scan
				memcpy(my_svc_uuid.value, msg.uuid.u128.value, 16);

		/* Start scanning once usb command is recieved form c sharp application */
 			start_scan();
                    break;
                default:
                    break;
            }
        }
    }
}
/* NimBLE host task */
void host_task(void *param)
{
    ESP_LOGI(TAG, "BLE Host Task Started");
    nimble_port_run();
    nimble_port_freertos_deinit();
}

void start_nimble_ble(void)
{
    /* Initialize NVS */
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    /* Initialize NimBLE Stack */
    ret = nimble_port_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to init nimble %d", ret);
        return;
    }

    /* Set the synchronization callback */
    ble_hs_cfg.sync_cb = on_sync;
	    /* Start the host task thread */
    nimble_port_freertos_init(host_task);



    /* usb command task creations */
     xTaskCreate(ble_config_task, "ble_config", 4096, NULL, 5, NULL);




}

