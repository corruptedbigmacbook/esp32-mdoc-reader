### Sammple of my output currently 



- I (1904) BLE_SCANNER: Device discovered! Address: 63:d3:e0:74:1d:26
- I (1914) BLE_SCANNER: RSSI:             -52 dBm
- I (1914) BLE_SCANNER: Flags:            0x02
- I (1924) BLE_SCANNER: UUID128[0]: dd124ad2-ea8f-38c5-cece-5a48e78467b9
- I (1924) BLE_SCANNER: -----------------------------
- I (1934) NimBLE: GAP procedure initiated: connect;
- I (1934) NimBLE: peer_addr_type=1 peer_addr=
- I (1944) NimBLE: 63:d3:e0:74:1d:26
- I (1944) NimBLE: scan_itvl=16 scan_window=16 itvl_min=24 itvl_max=40 latency=0 supervision_timeout=256 min_ce_len=0 max_ce_len=0 own_addr_type=0

- I (2474) NimBLE: Connection establishedI (1904) BLE_SCANNER: Device discovered! Address: 63:d3:e0:74:1d:26
- I (1914) BLE_SCANNER: RSSI:             -52 dBm
- I (1914) BLE_SCANNER: Flags:            0x02
- I (1924) BLE_SCANNER: UUID128[0]: dd124ad2-ea8f-38c5-cece-5a48e78467b9
- I (1924) BLE_SCANNER: -----------------------------
- I (1934) NimBLE: GAP procedure initiated: connect;
- I (1934) NimBLE: peer_addr_type=1 peer_addr=
- I (1944) NimBLE: 63:d3:e0:74:1d:26
-- I (1944) NimBLE: scan_itvl=16 scan_window=16 itvl_min=24 itvl_max=40 latency=0 supervision_timeout=256 min_ce_len=0 max_ce_len=0 own_addr_type=0

- I (2474) NimBLE: Connection established



### Explanation:

- The ESP32 scans for nearby BLE advertisements.
- When a device advertising the expected 128-bit service UUID is found, its Bluetooth address and RSSI are logged.
- The scanner initiates a BLE connection using the discovered device address.
- NimBLE reports the connection parameters used for the BLE link.
- Finally, the message Connection established confirms that the ESP32 has successfully connected to the mdoc application and is ready for the next stage of the protocol (GATT service and characteristic discovery).

