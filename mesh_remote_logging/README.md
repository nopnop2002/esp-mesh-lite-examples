# mesh_remote_logging
Redirect the ESP_LOGx() output from all nodes to a single server.   
The output from ESP_LOGx() is transmitted via UDP packets.   
Messages from leaf nodes are forwarded through the root node.   
```
   python3                        ESP32
+-----------+                 +------------+
|           |<--UDP packets---| ESP_LOGx() |
|           |                 |    root    |                     ESP32
|UDP Listner|                 |            |                 +------------+
|           |                 |            |                 | ESP_LOGx() |
|           |<--UDP packets---|<===========|<--UDP packets---|    leaf    |
+-----------+                 +------------+                 +------------+
```

# Software requirements
ESP-IDF V5.0 or later.   
ESP-IDF V4.4 release branch reached EOL in July 2024.   

# Hardware requirements
- At least 2 x ESP32 development boards
- 1 x router that supports 2.4G
- 1 x host computer connected to the network and capable of running Python3

# Installation
```
git clone https://github.com/espressif/esp-mesh-lite
cd esp-mesh-lite/examples/mesh_remote_logging
idf.py menuconfig
idf.py flash
```

# Configuration
The IP address of a UDP server must be a unicast address.   
<img width="659" height="486" alt="config-top" src="https://github.com/user-attachments/assets/5b720601-2af7-47e5-b16f-73a84af09140" />
<img width="659" height="486" alt="config-app" src="https://github.com/user-attachments/assets/5e179caf-e307-4811-84ca-a48b268ade15" />

# View Logging using python
This includes logs from `ESP_LOGx()` executed on three nodes.   
```
$ python3 udp-server.py
args.port=8090
+====================+
| UDP Logging Server |
+====================+

c8:c9:a3:cf:10:c4>I (2901247) MAIN: System information, channel: 6, layer: 1, self mac: c8:c9:a3:cf:10:c4, parent bssid: fe:b7:97:36:de:52, parent rssi: -44, free heap: 170716
c8:c9:a3:cf:10:c4>I (2901247) MAIN: All node number: 3
c8:c9:a3:cf:10:c4>I (2901247) MAIN: Child mac: 3c:71:bf:9d:bd:00
c8:c9:a3:cf:10:c4>I (2901257) MAIN: Child mac: 08:d1:f9:29:7a:44
3c:71:bf:9d:bd:00>I (2861237) MAIN: System information, channel: 6, layer: 2, self mac: 3c:71:bf:9d:bd:00, parent bssid: c8:c9:a3:cf:10:c5, parent rssi: -28, free heap: 176580
08:d1:f9:29:7a:44>I (1761228) MAIN: System information, channel: 6, layer: 2, self mac: 08:d1:f9:29:7a:44, parent bssid: c8:c9:a3:cf:10:c5, parent rssi: -34, free heap: 176728
c8:c9:a3:cf:10:c4>I (2911247) MAIN: System information, channel: 6, layer: 1, self mac: c8:c9:a3:cf:10:c4, parent bssid: fe:b7:97:36:de:52, parent rssi: -45, free heap: 171088
c8:c9:a3:cf:10:c4>I (2911247) MAIN: All node number: 3
c8:c9:a3:cf:10:c4>I (2911247) MAIN: Child mac: 3c:71:bf:9d:bd:00
c8:c9:a3:cf:10:c4>I (2911257) MAIN: Child mac: 08:d1:f9:29:7a:44
3c:71:bf:9d:bd:00>I (2871237) MAIN: System information, channel: 6, layer: 2, self mac: 3c:71:bf:9d:bd:00, parent bssid: c8:c9:a3:cf:10:c5, parent rssi: -28, free heap: 176580
08:d1:f9:29:7a:44>I (1771228) MAIN: System information, channel: 6, layer: 2, self mac: 08:d1:f9:29:7a:44, parent bssid: c8:c9:a3:cf:10:c5, parent rssi: -36, free heap: 176728
c8:c9:a3:cf:10:c4>I (2921247) MAIN: System information, channel: 6, layer: 1, self mac: c8:c9:a3:cf:10:c4, parent bssid: fe:b7:97:36:de:52, parent rssi: -43, free heap: 171088
c8:c9:a3:cf:10:c4>I (2921247) MAIN: All node number: 3
c8:c9:a3:cf:10:c4>I (2921247) MAIN: Child mac: 3c:71:bf:9d:bd:00
c8:c9:a3:cf:10:c4>I (2921257) MAIN: Child mac: 08:d1:f9:29:7a:44
3c:71:bf:9d:bd:00>I (2881237) MAIN: System information, channel: 6, layer: 2, self mac: 3c:71:bf:9d:bd:00, parent bssid: c8:c9:a3:cf:10:c5, parent rssi: -26, free heap: 176580
08:d1:f9:29:7a:44>I (1781228) MAIN: System information, channel: 6, layer: 2, self mac: 08:d1:f9:29:7a:44, parent bssid: c8:c9:a3:cf:10:c5, parent rssi: -34, free heap: 176728
```

# View Logging using Windows Application
We can also use [this](https://apps.microsoft.com/detail/9p4nn1x0mmzr?hl=ja-JP&gl=JP) as Logging Viewer.   
<img width="1057" height="626" alt="UDP_Broadcast_Receiver" src="https://github.com/user-attachments/assets/2e855249-17f0-4fe6-8cee-99d33c0ba33d" />

# Using linux rsyslogd as logger   
We can forward logging to rsyslogd on Linux machine.   
Configure with port number = 514.   
<img width="659" height="486" alt="config-rsyslogd" src="https://github.com/user-attachments/assets/34c3be6c-9058-4880-8da4-13942fe01561" />

The rsyslog server on linux can receive logs from outside.   
Execute the following command on the Linux machine that will receive the logging data.   
Please note that enabling ufw will close port 22 and you will lose remote connections.   
I used Ubuntu 22.04.   

```
$ cd /etc/rsyslog.d/

$ sudo vi 99-remote.conf
module(load="imudp")
input(type="imudp" port="514")

if $fromhost-ip != '127.0.0.1' and $fromhost-ip != 'localhost' then {
    action(type="omfile" file="/var/log/remote")
    stop
}

$ sudo ufw enable
Firewall is active and enabled on system startup

$ sudo ufw allow 514/udp
Rule added
Rule added (v6)

$ sudo ufw allow 22/tcp
Rule added
Rule added (v6)

$ sudo systemctl restart rsyslog

$ ss -nulp | grep 514
UNCONN 0      0            0.0.0.0:514        0.0.0.0:*
UNCONN 0      0               [::]:514           [::]:*

$ sudo ufw status
Status: active

To                         Action      From
--                         ------      ----
514/udp                    ALLOW       Anywhere
22/tcp                     ALLOW       Anywhere
514/udp (v6)               ALLOW       Anywhere (v6)
22/tcp (v6)                ALLOW       Anywhere (v6)
```

Logging from esp-idf goes to /var/log/remote.   
```
$ tail -f /var/log/remote
May 27 08:45:16 192.168.10.111 a4: cf:12:05:c6:34>I (36117) MAIN: TCP write, size=83 ret=83
May 27 08:45:19 192.168.10.111 a4: cf:12:05:c6:34>I (39120) MAIN: TCP write, size=83 ret=83
May 27 08:45:22 192.168.10.111 a4: cf:12:05:c6:34>I (42122) MAIN: TCP write, size=83 ret=83
May 27 08:45:25 192.168.10.111 a4: cf:12:05:c6:34>I (45125) MAIN: TCP write, size=83 ret=83
May 27 08:45:53 192.168.10.113 c8: c9:a3:cf:10:c4>I (4725) MAIN: TCP client write task is running
May 27 08:45:54 192.168.10.113 c8: c9:a3:cf:10:c4>I (5230) MAIN: Create a tcp client, ip: 192.168.10.46, port: 8070
May 27 08:45:55 192.168.10.113 c8: c9:a3:cf:10:c4>I (6405) wifi:
May 27 08:45:55 192.168.10.113 c8: c9:a3:cf:10:c4>new:<1,1>, old:<1,1>, ap:<1,1>, sta:<1,0>, prof:1, snd_ch_cfg:0x0
May 27 08:45:55 192.168.10.113 c8: c9:a3:cf:10:c4>
May 27 08:45:55 192.168.10.113 c8: c9:a3:cf:10:c4>I (6407) wifi:
May 27 08:45:55 192.168.10.113 c8: c9:a3:cf:10:c4>station: 3c:71:bf:9d:bd:00 join, AID=1, bgn, 40U
May 27 08:45:55 192.168.10.113 c8: c9:a3:cf:10:c4>
May 27 08:45:55 192.168.10.113 c8: c9:a3:cf:10:c4>I (6448) bridge_wifi: STA Connecting to the AP again...
May 27 08:45:55 192.168.10.113 c8: c9:a3:cf:10:c4>I (6521) esp_netif_lwip: DHCP server assigned IP to a client, IP is: 192.168.5.2
May 27 08:45:56 192.168.10.113 3c: 71:bf:9d:bd:00>I (4558) MAIN: TCP client write task is running
May 27 08:45:57 192.168.10.113 3c: 71:bf:9d:bd:00>I (5062) MAIN: Create a tcp client, ip: 192.168.10.46, port: 8070
May 27 08:45:57 192.168.10.113 c8: c9:a3:cf:10:c4>I (8243) MAIN: TCP write, size=83 ret=83
May 27 08:45:58 192.168.10.113 c8: c9:a3:cf:10:c4>I (9033) wifi:
May 27 08:45:58 192.168.10.113 c8: c9:a3:cf:10:c4>new:<1,1>, old:<1,1>, ap:<1,1>, sta:<1,0>, prof:1, snd_ch_cfg:0x0
May 27 08:45:58 192.168.10.113 c8: c9:a3:cf:10:c4>
May 27 08:45:58 192.168.10.113 c8: c9:a3:cf:10:c4>I (9036) wifi:
May 27 08:45:58 192.168.10.113 c8: c9:a3:cf:10:c4>station: a4:cf:12:05:c6:34 join, AID=2, bgn, 40U
May 27 08:45:58 192.168.10.113 c8: c9:a3:cf:10:c4>
May 27 08:45:58 192.168.10.113 c8: c9:a3:cf:10:c4>I (9167) bridge_wifi: STA Connecting to the AP again...
May 27 08:45:58 192.168.10.113 c8: c9:a3:cf:10:c4>I (9204) esp_netif_lwip: DHCP server assigned IP to a client, IP is: 192.168.5.3
May 27 08:45:59 192.168.10.113 a4: cf:12:05:c6:34>I (17442) MAIN: TCP client write task is running
May 27 08:45:59 192.168.10.113 a4: cf:12:05:c6:34>I (17946) MAIN: Create a tcp client, ip: 192.168.10.46, port: 8070
May 27 08:46:00 192.168.10.113 3c: 71:bf:9d:bd:00>I (8074) MAIN: TCP write, size=83 ret=83
May 27 08:46:00 192.168.10.113 c8: c9:a3:cf:10:c4>I (11246) MAIN: TCP write, size=83 ret=83
May 27 08:46:02 192.168.10.113 a4: cf:12:05:c6:34>I (20962) MAIN: TCP write, size=83 ret=83
```

# API
```
// Start remote logging
uint8_t sta_mac[6] = {0};
esp_wifi_get_mac(WIFI_IF_STA, sta_mac);
char mac[20];
snprintf(mac, sizeof(mac), MACSTR, MAC2STR(sta_mac));
printf("mac=[%s]\n", mac);
remote_logging_init(mac, 1);
```
