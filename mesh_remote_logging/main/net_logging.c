#include <stdio.h>
#include <inttypes.h>
#include <string.h>
#include <assert.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/message_buffer.h"
#include "lwip/sockets.h"

#include "esp_system.h"
#include "esp_log.h"

#include "net_logging.h"

MessageBufferHandle_t xMessageBufferUDP = NULL;
bool writeToStdout;

int logging_vprintf( const char *fmt, va_list l ) {
	// Convert according to format
	char buffer[xItemSize];
	//int buffer_len = vsprintf(buffer, fmt, l);
	int buffer_len = vsnprintf(buffer, xItemSize, fmt, l);

#if 0
	xItemSize > buffer_len
	I (307) MAIN: xItemSize=20 buffer_len=11 strlen(buffer)=11
	I (307) MAIN: buffer=[76 61 6c 75 65 3a 20 31 30 30 0a]

	xItemSize = buffer_len
	I (307) MAIN: xItemSize=11 buffer_len=11 strlen(buffer)=10
	I (307) MAIN: buffer=[76 61 6c 75 65 3a 20 31 30 30 00]

	xItemSize < buffer_len
	I (307) MAIN: xItemSize=10 buffer_len=11 strlen(buffer)=9
	I (307) MAIN: buffer=[76 61 6c 75 65 3a 20 31 30 00 00]
#endif

	//printf("logging_vprintf buffer_len=%d\n",buffer_len);
	//printf("logging_vprintf buffer=[%.*s]\n", buffer_len, buffer);
	// Send MessageBuffer
	if (buffer_len > 0) {
		BaseType_t xHigherPriorityTaskWoken = pdFALSE;
		size_t sended;
		if (xMessageBufferUDP != NULL) {
			sended = xMessageBufferSendFromISR(xMessageBufferUDP, &buffer, strlen(buffer), &xHigherPriorityTaskWoken);
			assert(sended == strlen(buffer));
		}
	}

	// Write to stdout
	if (writeToStdout) {
		return vprintf( fmt, l );
	} else {
		return 0;
	}
}

void _dump(char *id, char *data, int len)
{
  int i;
  printf("[%s]\n",id);
  for(i=0;i<len;i++) {
	printf("%0x ",data[i]);
	if ( (i % 10) == 9) printf("\n");
  }
  printf("\n");
}

// UDP Client Task
void udp_client(void *pvParameters) {
	PARAMETER_t *task_parameter = pvParameters;
	PARAMETER_t param;
	memcpy((char *)&param, task_parameter, sizeof(PARAMETER_t));
	printf("Start:param.port=%d param.ipv4=[%s] param.mac=[%s]\n", param.port, param.ipv4, param.mac);

	struct sockaddr_in addr;
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(param.port);
	//addr.sin_addr.s_addr = htonl(INADDR_BROADCAST); /* send message to 255.255.255.255 */
	//addr.sin_addr.s_addr = inet_addr("255.255.255.255"); /* send message to 255.255.255.255 */
	addr.sin_addr.s_addr = inet_addr(param.ipv4);

	// Create the socket
	int fd;
	int ret;
	fd = lwip_socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP ); // Create a UDP socket.
	if (fd < 0) {
		printf("lwip_socket fail\n");
		vTaskDelete(NULL);
	}

	// Allocate a receive buffer
	char *rx_buffer = malloc(xItemSize);
	if (rx_buffer == NULL) {
		printf("rx_buffer malloc fail\n");
		vTaskDelete(NULL);
	}

	// Allocate a transmit buffer
	char *tx_buffer = malloc(xItemSize+20);
	if (tx_buffer == NULL) {
		printf("tx_buffer malloc fail\n");
		vTaskDelete(NULL);
	}

	// Notify that preparations are complete
	xTaskNotifyGive(param.taskHandle);

	while(1) {
		size_t rx_len = xMessageBufferReceive(xMessageBufferUDP, rx_buffer, xItemSize, portMAX_DELAY);
		//printf("xMessageBufferReceive rx_len=%d\n", rx_len);
		if (rx_len > 0) {
			//printf("xMessageBufferReceive rx_buffer=[%.*s]\n",rx_len, rx_buffer);
			//_dump("rx_buffer", rx_buffer, rx_len);
			size_t tx_len = rx_len + strlen(param.mac) + 1;
			//printf("xMessageBufferReceive tx_len=%d",tx_len);
			strcpy(tx_buffer, param.mac);
			strcat(tx_buffer, ">");
			strcat(tx_buffer, rx_buffer);
			//_dump("tx_buffer", tx_buffer, tx_len);

			ret = lwip_sendto(fd, tx_buffer, tx_len, 0, (struct sockaddr *)&addr, sizeof(addr));
			if (ret !=	tx_len) {
				printf("lwip_sendto fail\n");
				break;
			}
		} else {
			printf("xMessageBufferReceive fail\n");
			break;
		}
	} // end while

	// Close socket
	ret = lwip_close(fd);
	LWIP_ASSERT("ret == 0", ret == 0);
	vTaskDelete( NULL );
}

esp_err_t remote_logging_init(char * mac, bool enableStdout)
{
	// Create MessageBuffer
	xMessageBufferUDP = xMessageBufferCreate(xBufferSizeBytes);
	configASSERT( xMessageBufferUDP );

	// Start UDP client task
	PARAMETER_t param;
	param.port = CONFIG_UDP_SERVER_PORT;
	strcpy(param.ipv4, CONFIG_UDP_SERVER_IP);
	strcpy(param.mac, mac);
	param.taskHandle = xTaskGetCurrentTaskHandle();
	xTaskCreate(udp_client, "UDP", 1024*4, (void *)&param, 2, NULL);

	// Wait for ready to receive notify
	uint32_t value = ulTaskNotifyTake( pdTRUE, pdMS_TO_TICKS(1000) );
	printf("ulTaskNotifyTake=%"PRIi32"\n", value);
	if (value == 0) {
		printf("stop remote logging\n");
		vMessageBufferDelete(xMessageBufferUDP);
		xMessageBufferUDP = NULL;
	}

	// Set function used to output log entries.
	writeToStdout = enableStdout;
	esp_log_set_vprintf(logging_vprintf);
	return ESP_OK;
}
