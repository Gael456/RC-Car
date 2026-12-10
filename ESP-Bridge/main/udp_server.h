/**
 * @file udp_server.h
 *
 * UDP server that receives "left,right" drive commands over Wi-Fi and
 * forwards them to the Tiva through uart_link_send().
 */
#pragma once            // include guard: safe to include from several files

// Standard C and FreeRTOS
#include <string.h>
#include <sys/param.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// ESP-IDF system, logging and networking
#include "esp_system.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"

// lwIP BSD-style sockets: socket(), bind(), recvfrom(), sockaddr types
#include "lwip/err.h"
#include "lwip/sockets.h"
#include "lwip/sys.h"
#include <lwip/netdb.h>



/**
 * @brief FreeRTOS task that receives UDP drive commands and forwards them to the Tiva.
 *
 * Listens on UDP port 5000 for "left,right" text commands and sends valid
 * ones to the Tiva with uart_link_send(). Runs forever.
 *
 * Start it once Wi-Fi is connected, for example:
 * xTaskCreate(udp_server_task, "udp_server", 4096, (void*)AF_INET, 5, NULL);
 *
 * @param pvParameters Address family, cast to a pointer; must be AF_INET.
 * @return None (the task does not return)
 */
void udp_server_task(void *pvParameters);
