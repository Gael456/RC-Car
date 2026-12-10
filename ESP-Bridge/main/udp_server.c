/**
 * @file udp_server.c
 *
 * UDP server that receives drive commands over Wi-Fi and forwards them to the
 * Tiva over UART.
 *
 * Each packet holds one command as text, "left,right" (e.g. "5000,-5000"),
 * the same format the Tiva's command parser expects. Valid commands are passed
 * to uart_link_send(); malformed or out-of-range packets are logged and
 * dropped.
 *
 * Based on ESP-IDF's BSD socket UDP server example (Public Domain / CC0),
 * reduced to IPv4 only.
 */
#include "udp_server.h"
// UART link to the Tiva: uart_link_send()
#include "uart_link.h"

#define PORT 5000   // UDP port to listen on; senders (e.g. udp_test.py) must use the same port

static const char *TAG = "udp_server";   // Tag printed in front of this module's log lines

/**
 * @brief FreeRTOS task: receives UDP drive commands and forwards them to the Tiva.
 *
 * Creates a UDP socket bound to PORT on every interface, then loops forever:
 * waits for a packet, parses it as "left,right", checks both values fit in
 * int16_t and sends them with uart_link_send(). Bad packets are skipped. If
 * receiving fails, the socket is closed and a new one is created.
 *
 * Start it with xTaskCreate() after Wi-Fi has an IP address (wifi_init_sta()
 * returns), passing AF_INET as the parameter.
 *
 * @param pvParameters Address family, cast to a pointer; must be AF_INET.
 * @return Never returns; deletes itself only if a socket cannot be created.
 */
void udp_server_task(void *pvParameters)
{
    char rx_buffer[128];                    // Received packet text (one byte kept for the terminator)
    int addr_family = (int)pvParameters;    // AF_INET, passed in by xTaskCreate()
    int ip_protocol = 0;                    // Set to IPPROTO_IP below
    struct sockaddr_in dest_addr = {0};     // Local address to bind: any interface, PORT
    int first = 0;                          // Parsed left side speed
    int second = 0;                         // Parsed right side speed
    int x = 0;                              // Number of values sscanf() read (2 = valid)
    

    // Outer loop: (re)create the socket. Runs again whenever receiving fails.
    while (1) {

        // Listen on every interface (INADDR_ANY) at PORT, in network byte order
        if (addr_family == AF_INET) {
            dest_addr.sin_addr.s_addr = htonl(INADDR_ANY);
            dest_addr.sin_family = AF_INET;
            dest_addr.sin_port = htons(PORT);
            ip_protocol = IPPROTO_IP;
        }

        // Create a UDP (datagram) socket; give up and end the task if this fails
        int sock = socket(addr_family, SOCK_DGRAM, ip_protocol);
        if (sock < 0) {
            ESP_LOGE(TAG, "Unable to create socket: errno %d", errno);
            break;
        }
        ESP_LOGI(TAG, "Socket created");


        // Attach the socket to PORT so packets sent there arrive here.
        // Note: a failed bind is logged but not handled yet; the code carries on.
        int err = bind(sock, (struct sockaddr *)&dest_addr, sizeof(dest_addr));
        if (err < 0) {
            ESP_LOGE(TAG, "Socket unable to bind: errno %d", errno);
        }
        ESP_LOGI(TAG, "Socket bound, port %d", PORT);

        struct sockaddr_storage source_addr;        // Filled in with the sender's address
        socklen_t socklen = sizeof(source_addr);    // Size of source_addr, for recvfrom()


        // Inner loop: handle one packet per pass
        while (1) {
            ESP_LOGI(TAG, "Waiting for data");

            // Block until a packet arrives; leave room for the terminator
            int len = recvfrom(sock, rx_buffer, sizeof(rx_buffer) - 1, 0, (struct sockaddr *)&source_addr, &socklen);

            // Receive error: leave the inner loop to close and recreate the socket
            if (len < 0) {
                ESP_LOGE(TAG, "recvfrom failed: errno %d", errno);
                break;
            }
            // Packet received
            else {
                rx_buffer[len] = 0;     // Terminate the text so it can be printed and parsed as a string
                ESP_LOGI(TAG, "%s", rx_buffer);

                // Parse "left,right" into two integers; x is how many were read
                x = sscanf(rx_buffer, "%d,%d", &first, &second);
                // Skip packets that are not two comma-separated numbers
                if(x < 2)
                {
                    ESP_LOGW(TAG, "Rejected packet \"%s\": expected left,right", rx_buffer);
                    continue;
                }
                // Skip values that would wrap when converted to int16_t for uart_link_send()
                else if (-32768 > first || first > 32767 || -32768 > second || second > 32767)
                {
                    ESP_LOGW(TAG, "Rejected packet \"%s\": out of range", rx_buffer);
                    continue;
                }
                // Valid command: send it to the Tiva as "left,right\r"
                uart_link_send(first, second);

                
            }
            
        }

        // Close the failed socket; the outer loop then creates a new one
        if (sock != -1) {
            ESP_LOGE(TAG, "Shutting down socket and restarting...");
            shutdown(sock, 0);
            close(sock);
        }
    }
    // Only reached if socket() failed: a FreeRTOS task must delete itself rather than return
    vTaskDelete(NULL);
}
