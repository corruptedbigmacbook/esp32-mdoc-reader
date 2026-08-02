#include "esp_log.h"
#include "nvs_flash.h"

/* NimBLE */
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "host/util/util.h"        
#include "services/gap/ble_svc_gap.h"


/* Hardcoded target service UUID */
#define MY_TARGET_SERVICE_UUID    0x1234 

static const char *TAG = "BLE_SCANNER";

/* GAP event callback to process scan results */
static int gap_event_cb(struct ble_gap_event *event, void *arg)
{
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

    break;

        

       
    case BLE_GAP_EVENT_DISC_COMPLETE:
        ESP_LOGI(TAG, "Scan discovery complete; reason=%d", event->disc_complete.reason);
        break;

    default:
        break;
    }
    return 0;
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
    disc_params.filter_duplicates = 1; // 1 to  filter out repeat advertisements
    disc_params.passive = 0;           // 0 ACtive  scan (scan requests)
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

/* Callback triggered when the host and controller are synced */
static void on_sync(void)
{
    int rc = ble_hs_util_ensure_addr(0);
    assert(rc == 0);

    /* Start scanning once synced */
    start_scan();
}

/* NimBLE host task */
void host_task(void *param)
{
    ESP_LOGI(TAG, "BLE Host Task Started");
    nimble_port_run();
    nimble_port_freertos_deinit();
}

void app_main(void)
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
}
