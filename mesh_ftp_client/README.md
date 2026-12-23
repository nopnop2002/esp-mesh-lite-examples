# mesh_ftp_client
FTP client for esp-mesh-lite.   
Only the root node can act as an ftp client.   
Leaf nodes communicate with the root node via internal communication.   
```
                          ESP32(root)                ESP32(leaf)
+----------+             +----------+               +----------+
|          |             |          |               |          |
|FTP Server|<--FTP Put---|FTP Client|<--(Internal)--|          |
|          |             |          |               |          |
+----------+             +----------+               +----------+
```

# Software requirements
ESP-IDF V5.0 or later.   
ESP-IDF V4.4 release branch reached EOL in July 2024.   
I used [this](https://github.com/nopnop2002/esp-idf-ftpClient) component.   

# Hardware requirements
- At least 2 x ESP32 development boards
- 1 x router that supports 2.4G
- 1 x host computer connected to the network and running FTP server (optional)   
	You can use a public FTP server, such as ftp.dlptest.com.   

# Installation
```
git clone https://github.com/nopnop2002/esp-mesh-lite-examples
cd esp-mesh-lite-examples/mesh_ftp_client
idf.py menuconfig
idf.py flash
```

# Configuration   
Set the information of your access point and your HTTP server.   
![Image](https://github.com/user-attachments/assets/28ee4b1b-541a-4bc0-9d20-4c70e0e60452)
![Image](https://github.com/user-attachments/assets/218ee65f-d94c-403d-b576-dc82eb8db4e7)

## WiFi Setting
Set the information of your access point.   
![Image](https://github.com/user-attachments/assets/3c873f51-cb79-4ae2-b980-1d49ea2f9245)

## Server Setting
Set the information of your FTP server.   
The default server is [this](https://dlptest.com/ftp-test/) public server.   
The files will be stored for 10 minutes before being deleted.   
![Image](https://github.com/user-attachments/assets/54e845bf-9c3e-4db6-8fa6-7e17cdcaac79)

# Root node
The root node stores the file on the FTP server.
```
I (1443513) FTP-CLIENT: ftpClientPut /root/mesh-lite.txt ---> mesh-lite.txt
```


mesh-lite.txt contains information about the root node and leaf node.   
```
$ cat mesh-lite.txt
System information, channel: 6, layer: 1, self mac: 3c:71:bf:9d:bd:01, parent bssid: fe:b7:97:36:de:52, parent rssi: -44, free heap: 166460
System information, channel: 6, layer: 2, self mac: c8:c9:a3:cf:10:c5, parent bssid: 3c:71:bf:9d:bd:01, parent rssi: -27, free heap: 171084
System information, channel: 6, layer: 2, self mac: 08:d1:f9:29:7a:45, parent bssid: 3c:71:bf:9d:bd:01, parent rssi: -19, free heap: 178892
System information, channel: 6, layer: 1, self mac: 3c:71:bf:9d:bd:01, parent bssid: fe:b7:97:36:de:52, parent rssi: -45, free heap: 166248
System information, channel: 6, layer: 2, self mac: c8:c9:a3:cf:10:c5, parent bssid: 3c:71:bf:9d:bd:01, parent rssi: -26, free heap: 171296
System information, channel: 6, layer: 2, self mac: 08:d1:f9:29:7a:45, parent bssid: 3c:71:bf:9d:bd:01, parent rssi: -28, free heap: 178892
```

