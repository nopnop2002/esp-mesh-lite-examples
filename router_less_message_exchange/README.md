# router_less_message_exchange
esp-mesh-lite allows for network configuration without using a WiFi router.   
An official sample is available [here](https://github.com/espressif/esp-mesh-lite/tree/master/examples/no_router).   
The official sample allows you to build a router-less mesh network, but it does not have the ability to exchange data between nodes.   
Therefore, we added a function for exchanging data between nodes.   


# Software requirements
ESP-IDF V5.0 or later.   
ESP-IDF V4.4 release branch reached EOL in July 2024.   

# Hardware requirements
- At least 2 x ESP32 development boards   
	No WiFi router is required.

# Installation
```
git clone https://github.com/nopnop2002/esp-mesh-lite-examples
cd esp-mesh-lite-examples/router_less_message_exchange
idf.py menuconfig
idf.py flash
```

# Configuration   
One device must be configured as the root node and the other devices as leaf nodes.   
![Image](https://github.com/user-attachments/assets/28ee4b1b-541a-4bc0-9d20-4c70e0e60452)
![Image](https://github.com/user-attachments/assets/9f7c6490-0865-43f5-ac56-dae0bce6115d)

You can select JSON format or RAW format.   
![Image](https://github.com/user-attachments/assets/2cfddadc-cba8-4d92-8ce5-231ef553ef06)

You can enable AES encryption.   
Communication between nodes within a Mesh network can be encrypted with AES128 using esp_mesh_lite_aes_set_key.   
If you enable AES encryption, __it must be enabled on all nodes.__   
![Image](https://github.com/user-attachments/assets/87e9cd01-8319-4fc6-9a50-d703e0d41a16)


# Send data in JSON format   
To send data to other nodes, use the following function:   
```esp_mesh_lite_send_msg(ESP_MESH_LITE_JSON_MSG, &config)```   

Specify these in `config.json_msg`.   
```
 * @param[in] send_msg        The message to be sent.
 * @param[in] expect_msg      The type of message expected to be received.
 *                            If the corresponding message type is received, stop retransmission.
 * @param[in] max_retry       The maximum number of retransmissions.
 * @param[in] retry_interval  The interval (in milliseconds) between retransmissions.
 *                            The value must be a multiple of 100 and at least 100 ms.
 * @param[in] req_payload     The message payload. This parameter will not be freed in this API.
 * @param[in] resend          The function pointer for sending the message.
 *                            Possible functions include:
 *                            - esp_mesh_lite_send_broadcast_msg_to_child()
 *                            - esp_mesh_lite_send_broadcast_msg_to_parent()
 *                            - esp_mesh_lite_send_msg_to_root()
 *                            - esp_mesh_lite_send_msg_to_parent()
```

Function pointer to the send message function. is one of the following:   
- esp_mesh_lite_send_broadcast_msg_to_child()   
	All child nodes receive the message.   
	However, the grandchild nodes do not receive the message.   
	The child node's receive handler must forward the message to further child nodes.   
- esp_mesh_lite_send_broadcast_msg_to_parent()   
	The parent node's application layer callback will NOT receive the message,   
	but other child nodes under the same parent (=sibling node) will receive it.   
- esp_mesh_lite_send_msg_to_root()   
	Only the root node will receive the message.   
- esp_mesh_lite_send_msg_to_parent()   
	Only the parent node will receive the message.   
	The sender's direct parent can process the message in its application layer callback.   

The sent message will be received by a callback function.   
The callback function is defined using ```esp_mesh_lite_msg_action_list_register()```.   
The callback function definition follows this format:   
```
typedef struct esp_mesh_lite_msg_action {
    const char* type;         /**< The type of message sent */
    const char* rsp_type;     /**< The message type expected to be received. When a message of the expected type is received, stop retransmitting.
                                If set to NULL, it will be sent until the maximum number of retransmissions is reached. */
    msg_process_cb_t process; /**< The callback function when receiving the 'type' message. The cjson information in the type message can be processed in this cb. */
} esp_mesh_lite_msg_action_t;
```

This project defines the following receive callbacks:   
A message of type "json_id_broadcast" indicates that it will be notified to `json_broadcast_handler()` within the child node.   
When `json_broadcast_handler()` receives data, there is no response.   
```
Root node                                            Child node
+--------------------------+                         +--------------------------+
|esp_mesh_lite_send_msg()  |---(json_id_broadcast)-->|json_broadcast_handler()  |
|                          |                         |                          |
+--------------------------+                         +--------------------------+
```

If a child node has grandchild nodes, the child node's receive handler must forward the message to them (the further child nodes).   
```
Root node                                            Child node                                           Grandchild node
+--------------------------+                         +--------------------------+                         +--------------------------+
|esp_mesh_lite_send_msg()  |---(json_id_broadcast)-->|json_broadcast_handler()  |---(json_id_broadcast)-->|json_broadcast_handler()  |
|                          |                         |esp_mesh_lite_send_msg()  |                         |                          |
+--------------------------+                         +--------------------------+                         +--------------------------+
```

A message of type "json_id_to_root" indicates that it will be notified to `json_to_root_handler()` within the root node.   
When `json_to_root_handler()` receives data, it responds with "json_id_to_root_ack".   
A message of type "json_id_to_root_ack" indicates that it will be notified to `json_to_root_ack_handler()` within the child node.   
A grandchild node communicates directly with the root node.   
```
Root node                                            Child node
+--------------------------+                         +--------------------------+
|json_to_root_handler()    |<---(json_id_to_root)----|esp_mesh_lite_send_msg()  |
|                          |--(json_id_to_root_ack)->|json_to_root_ack_handler()|
+--------------------------+                         +--------------------------+
```

A message of type "json_id_to_sibling" indicates that it will be notified to `json_to_sibling_handler()` within the sibling node.   
Sibling nodes are nodes that are at the same mesh level.   
When `json_to_sibling_handler()` receives data, there is no response.   
```
Root node                                            Child node
+--------------------------+                         +--------------------------+
|                          |                         |esp_mesh_lite_send_msg()  |
|                          |                         |                          |
+--------------------------+                         +--------------------------+
                                                                  |
                                                                  |
                                                     +--------------------------+
                                                     |json_to_sibling_handler() |
                                                     |                          |
                                                     +--------------------------+
```

A message of type "json_id_to_parent" indicates that it will be notified to `json_to_parent_handler()` within the paraent node.   
When `json_to_parent_handler()` receives data, it responds with "json_id_to_parent_ack".   
A message of type "json_id_to_parent_ack" indicates that it will be notified to `json_to_parent_ack_handler()` within the child node.   
```
Root node                                              Child node
+--------------------------+                           +----------------------------+
|json_to_parent_handler()  |<--(json_id_to_parent)-----|esp_mesh_lite_send_msg()    |
|                          |--(json_id_to_parent_ack)->|json_to_parent_ack_handler()|
+--------------------------+                           +----------------------------+
```

A grandchild node communicates only with its parent node.   
```
Root node                                              Child node                                               Grandchild node
+--------------------------+                           +----------------------------+                           +----------------------------+
|                          |                           |json_to_parent_handler()    |<--(json_id_to_parent)-----|esp_mesh_lite_send_msg()    |
|                          |                           |                            |--(json_id_to_parent_ack)->|json_to_parent_ack_handler()|
+--------------------------+                           +----------------------------+                           +----------------------------+
```


```
static const esp_mesh_lite_msg_action_t json_msgs_action[] = {
    /* Send JSON to the all node */
    {"json_id_broadcast", NULL, json_broadcast_handler},

    /* Send JSON to the sibling node */
    {"json_id_to_sibling", NULL, json_to_sibling_handler},

    /* Send JSON to the root node */
    {"json_id_to_root", "json_id_to_root_ack", json_to_root_handler},
    {"json_id_to_root_ack", NULL, json_to_root_ack_handler},

    /* Send JSON to the parent node */
    {"json_id_to_parent", "json_id_to_parent_ack", json_to_parent_handler},
    {"json_id_to_parent_ack", NULL, json_to_parent_ack_handler},

    {NULL, NULL, NULL} /* Must be NULL terminated */
};
```


# Send data in RAW format   
To send data to other nodes, use the following function:   
```esp_mesh_lite_send_msg(ESP_MESH_LITE_RAW_MSG, &config)```   

Specify these in `config.row_msg`.   
```
 * @param[in] msg_id            ID of the message to be sent.
 * @param[in] expect_resp_msg_id ID of the expected response message.
 * @param[in] max_retry         Maximum number of retransmissions.
 * @param[in] retry_interval    Interval between each retransmission (in milliseconds).
 *                              The value must be a multiple of 100 and at least 100 ms.
 * @param[in] data              Pointer to the data to be sent.
 * @param[in] size              Size of the data to be sent.
 * @param[in] raw_resend        Function pointer to the send message function.
 *                              - esp_mesh_lite_send_broadcast_raw_msg_to_child()
 *                              - esp_mesh_lite_send_broadcast_raw_msg_to_parent()
 *                              - esp_mesh_lite_send_raw_msg_to_root()
 *                              - esp_mesh_lite_send_raw_msg_to_parent()
```

Function pointer to the send message function is one of the following:   
- esp_mesh_lite_send_broadcast_raw_msg_to_child()   
- esp_mesh_lite_send_broadcast_raw_msg_to_parent()   
- esp_mesh_lite_send_raw_msg_to_root()   
- esp_mesh_lite_send_raw_msg_to_parent()   

The sent message will be received by a callback function.   
The callback function is defined using ```esp_mesh_lite_raw_msg_action_list_register()```.   
The callback function definition follows this format:   
```
typedef struct esp_mesh_lite_raw_msg_action {
    uint32_t msg_id;                  /**< The ID of the raw message sent */
    uint32_t resp_msg_id;             /**< The ID of the response message expected to be received. When a message with the expected ID is received, stop retransmitting.
                                       If set to 0, the message will be sent until the maximum number of retransmissions is reached. */
    raw_msg_process_cb_t raw_process; /**< The callback function when receiving the raw message. The raw message data can be processed in this callback. */
} esp_mesh_lite_raw_msg_action_t;
```

This project defines the following receive callbacks:   

```
#define RAW_MSG_ID_BROADCAST 1
#define RAW_MSG_ID_TO_SIBLING 2
#define RAW_MSG_ID_TO_ROOT 3
#define RAW_MSG_ID_TO_ROOT_RESP 4
#define RAW_MSG_ID_TO_PARENT 5
#define RAW_MSG_ID_TO_PARENT_RESP 6

static const esp_mesh_lite_raw_msg_action_t raw_msgs_action[] = {
    /* Send RAW to the all node */
    {RAW_MSG_ID_BROADCAST, 0, raw_broadcast_handler},

    /* Send RAW to the sibling node */
    {RAW_MSG_ID_TO_SIBLING, 0, raw_to_sibling_handler},

    /* Send RAW to the root node */
    {RAW_MSG_ID_TO_ROOT, RAW_MSG_ID_TO_ROOT_RESP, raw_to_root_handler},
    {RAW_MSG_ID_TO_ROOT_RESP, 0, raw_to_root_resp_handler},

    /* Send RAW to the parent node */
    {RAW_MSG_ID_TO_PARENT, RAW_MSG_ID_TO_PARENT_RESP, raw_to_parent_handler},
    {RAW_MSG_ID_TO_PARENT_RESP, 0, raw_to_parent_resp_handler},

    {0, 0, NULL} /* Must be NULL terminated */
};
```

# More information   
For more information, see [here](https://github.com/espressif/esp-mesh-lite/blob/master/components/mesh_lite/include/esp_mesh_lite_core.h).   

