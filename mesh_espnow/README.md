# mesh_espnow
This is a sample that uses ESPNOW within ESP-Mesh-Lite.   
Communication between nodes is performed using ESPNOW.   

```
+-------------+            +-------------+
|  Root Node  |<--ESPNOW-->|  Leaf node  |
+-------------+            +-------------+
```


# Software requirements
ESP-IDF V5.0 or later.   
ESP-IDF V4.4 release branch reached EOL in July 2024.   

# Hardware requirements
- At least 2 x ESP32 development boards   
- No WiFi router is required.

# Installation
```
git clone https://github.com/nopnop2002/esp-mesh-lite-examples
cd esp-mesh-lite-examples/mesh_espnow
idf.py menuconfig
idf.py flash
```

# Configuration   
One device must be configured as the root node and the other devices as leaf nodes.   
<img width="659" height="486" alt="config-top" src="https://github.com/user-attachments/assets/a50cef0e-9ef3-4ab2-9b1c-daf4630df41d" />
<img width="659" height="486" alt="config-app" src="https://github.com/user-attachments/assets/f62345cd-a853-45c2-b903-acf448176b60" />

# Sending to other nodes using ESPNOW   
Use the esp_mesh_lite_espnow_send interface to send data.   
Below is an example of how to use this in code:   
```
void user_send_espnow(uint8_t dst_mac[ESP_NOW_ETH_ALEN], const uint8_t *payload, uint8_t payload_len)
{
    if (esp_now_is_peer_exist(dst_mac) == false) {
        esp_now_peer_info_t *peer = malloc(sizeof(esp_now_peer_info_t));
        if (peer == NULL) {
            ESP_LOGE(TAG, "Malloc peer information fail");
            return;
        }
        memset(peer, 0, sizeof(esp_now_peer_info_t));
        peer->channel = 0;
        peer->ifidx = ESP_IF_WIFI_STA;
        peer->encrypt = false;
        // memcpy(peer->lmk, CONFIG_ESPNOW_LMK, ESP_NOW_KEY_LEN);
        memcpy(peer->peer_addr, dst_mac, ESP_NOW_ETH_ALEN);
        esp_now_add_peer(peer);
        free(peer);
    }

    if (esp_mesh_lite_espnow_send(ESPNOW_DATA_TYPE_RESERVE, dst_mac, payload, payload_len) != ESP_OK) {
        ESP_LOGE(TAG, "Send error");
    }
    return;
}
```

# Receiving from other nodes using ESPNOW   
Use the esp_mesh_lite_espnow_recv_cb_register() interface to register the ESPNOW receive callback.   
```
static esp_err_t espnow_recv_cb(const esp_now_recv_info_t *recv_info, const uint8_t *data, int len)
{
    esp_mesh_lite_espnow_event_t evt;
    espnow_recv_cb_t *recv_cb = &evt.info.recv_cb;

    if (recv_info->src_addr == NULL || data == NULL || len <= 0) {
        ESP_LOGE(TAG, "Receive cb arg error");
        return ESP_FAIL;
    }
    printf("receive from "MACSTR" data=[%.*s]\n", MAC2STR(recv_info->src_addr), len, data);

    // The receiving callback function when receiving ESP-NOW.
    // The receiving callback function also runs from the Wi-Fi task.
    // So, do not do lengthy operations in the callback function.
    // Instead, post the necessary data to a queue and handle it from a lower priority task.
    return ESP_OK;
}

esp_mesh_lite_espnow_recv_cb_register(ESPNOW_DATA_TYPE_RESERVE, espnow_recv_cb);
```
