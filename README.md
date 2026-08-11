### Sammple of my output currently 

- `I (376) USB_RX: USB Serial JTAG driver installed.`
- `I (376) USB_RX: Received 47 bytes: set_uuid 9d10db8c-3d39-6c84-5d89-f579fb847505`
- `I (376) command_parser: thread made into command parser`
- `I (386) USB_RX: Sending UUID to config queue`
- `I (386) USB_RX: UUID queued successfully`
- `I (396) USB_RX: command parse called`
- `I (396) BLE_SCANNER: BLE Host Task Started`
- `I (406) NimBLE: GAP procedure initiated: stop advertising.`
- `I (406) NimBLE: Failed to restore IRKs from store; status=8`
- `I (416) BLE_SCANNER: Waiting for UUID from usb coomunication...`
- `I (416) BLE_SCANNER: Received config message, type=0`
- `I (426) BLE_SCANNER: 05 75 84 fb 79 f5 89 5d 84 6c 39 3d 8c db 10 9d`
- `I (426) NimBLE: GAP procedure initiated: discovery;`
- `I (436) NimBLE: own_addr_type=0 filter_policy=0 passive=0 limited=0 filter_duplicates=0`
- `I (436) NimBLE: duration=forever`
- `I (446) BLE_SCANNER: Scan successfully started.`
- `I (446) BLE_SCANNER: Device discovered! Address: 66:47:ac:2e:a8:a0`
- `I (456) BLE_SCANNER: RSSI: -82 dBm`
- `I (456) BLE_SCANNER: Manufacturer Data:`
- `I (466) BLE_SCANNER: 4c 00 07 19 01 0a 20 04 01 80 02 11 84 47 18 6b`
- `I (466) BLE_SCANNER: 8c f4 21 f8 67 00 59 fc d5 28 65 eb 4e`
- `I (476) BLE_SCANNER: -----------------------------`
- `I (476) BLE_SCANNER: Device discovered! Address: bc:7e:8b:c6:5b:f3`
- `I (486) BLE_SCANNER: RSSI: -85 dBm`
- `I (486) BLE_SCANNER: Manufacturer Data:`
- `I (496) BLE_SCANNER: 75 00 42 04 01 80 66 bc 7e 8b c6 5b f3 be 7e 8b`
- `I (496) BLE_SCANNER: c6 5b f2 01 00 00 00 00 00 00`
- `I (506) BLE_SCANNER: -----------------------------`
- `I (506) BLE_SCANNER: Device discovered! Address: 45:56:55:46:ac:73`
- `I (516) BLE_SCANNER: RSSI: -65 dBm`
- `I (516) BLE_SCANNER: Flags: 0x02`
- `I (526) BLE_SCANNER: UUID128[0]: 9d10db8c-3d39-6c84-5d89-f579fb847505`
- `I (526) BLE_SCANNER: -----------------------------`
- `I (536) NimBLE: GAP procedure initiated: connect;`
- `I (536) NimBLE: peer_addr_type=1 peer_addr=`
- `I (536) NimBLE: 45:56:55:46:ac:73`
- `I (546) NimBLE: scan_itvl=16 scan_window=16 itvl_min=24 itvl_max=40 latency=0 supervision_timeout=256 min_ce_len=0 max_ce_len=0 own_addr_type=0`
- `I (556) main_task: Returned from app_main()`
- `I (1026) NimBLE: Connection established`
- `I (1026) NimBLE: GATT procedure initiated: discover all services`
- `I (1326) NimBLE: GATT procedure initiated: discover all characteristics;`
- `I (1326) NimBLE: start_handle=1 end_handle=9`
- `I (1626) NimBLE: GATT procedure initiated: discover all characteristics;`
- `I (1626) NimBLE: start_handle=20 end_handle=26`
- `I (1876) NimBLE: GATT procedure initiated: discover all characteristics;`
- `I (1876) NimBLE: start_handle=134 end_handle=137`
- `I (2076) NimBLE: GATT procedure initiated: discover all characteristics;`
- `I (2076) NimBLE: start_handle=138 end_handle=143`
- `I (2376) NimBLE: GATT procedure initiated: discover all characteristics;`
- `I (2376) NimBLE: start_handle=144 end_handle=65535`
- `I (2776) NimBLE: GATT procedure initiated: discover all descriptors;`
- `I (2776) NimBLE: chr_val_handle=136 end_handle=137`
- `I (2876) NimBLE: GATT procedure initiated: discover all descriptors;`
- `I (2876) NimBLE: chr_val_handle=140 end_handle=141`
- `I (2976) NimBLE: GATT procedure initiated: discover all descriptors;`
- `I (2976) NimBLE: chr_val_handle=146 end_handle=147`
- `I (3076) NimBLE: GATT procedure initiated: discover all descriptors;`
- `I (3076) NimBLE: chr_val_handle=151 end_handle=65535`




## USB Command Handling and BLE Connection Flow

The ESP32 firmware now supports receiving commands from the C# application over USB Serial/JTAG.

Each command starts with a keyword that identifies what action the ESP32 should perform. The firmware uses the command parser to determine the purpose of the received command and extract any parameters that follow it.

For example:

```text
set_uuid 9d10db8c-3d39-6c84-5d89-f579fb847505
```

The `set_uuid` keyword tells the ESP32 that a new BLE service UUID has been provided.

When a `set_uuid` command is received, the firmware performs the following flow:

```text
C# Application
      |
      |  set_uuid <service-uuid>
      v
USB Serial/JTAG
      |
      v
ESP32 Command Parser
      |
      v
Identify set_uuid command
      |
      v
Parse and store new service UUID
      |
      v
Send CONFIG_NEW_UUID through FreeRTOS queue
      |
      v
BLE task receives updated UUID
      |
      v
Stop current BLE scan
      |
      v
Update target service UUID
      |
      v
Restart BLE scan
      |
      v
Find advertisement containing matching UUID
      |
      v
Connect to matching BLE peripheral
      |
      v
Perform GATT service discovery
      |
      v
Log discovered services and characteristics
```

### Dynamic Service UUID Updates

The BLE scanner is no longer limited to a single hardcoded service UUID inside the ESP32 firmware.

The target UUID can now be updated dynamically from the C# application using the USB command interface.

When a new UUID is received while scanning, the ESP32 stops the current scan, updates its target UUID, and starts scanning again using the new value.

This allows the Windows-side application to determine which mdoc device the ESP32 should search for.

### GATT Discovery

After the ESP32 finds an advertisement containing the requested service UUID, it attempts to establish a BLE connection with that device.

Once connected, the firmware performs GATT discovery and logs the services and characteristics exposed by the peripheral.

Example output may contain information such as:

```text
Service: uuid=<service-uuid>
    Characteristic: uuid=<characteristic-uuid>
    Characteristic: uuid=<characteristic-uuid>
```

This provides the information needed for the next stage of development, where the required mdoc GATT characteristics can be identified and used for data exchange.

### Current Status

The current firmware is able to:

- Receive commands from the C# application over USB Serial/JTAG.
- Parse commands based on their command keyword.
- Receive and parse a `set_uuid` command.
- Pass updated configuration data to the BLE task using a FreeRTOS queue.
- Stop and restart BLE scanning when the target UUID changes.
- Search advertisements for the requested 128-bit service UUID.
- Connect to the matching BLE peripheral.
- Perform GATT service discovery after connection.
- Log discovered services and their characteristics.

### Next Steps

The next stage is to use the discovered mdoc characteristics for communication between the ESP32 and the connected mdoc device.
