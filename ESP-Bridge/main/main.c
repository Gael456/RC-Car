/**
 * @file main.c
 *
 * Entry point for the ESP32-S3 bridge between the controller and the Tiva.
 *
 * Start-up order: open the UART link to the Tiva, initialize NVS, connect to
 * Wi-Fi as a station, then start the UDP server task. From then on the UDP
 * task receives "left,right" drive commands over Wi-Fi and forwards them to
 * the Tiva over UART.
 */
#include <stdio.h>
#include "wifi_ap.h"
#include "nvs_flash.h"
#include "esp_log.h"
#include "uart_link.h"
#include "udp_server.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "main";   // Tag printed in front of this file's log lines

/**
 * @brief ESP-IDF entry point: sets up the hardware and network, then starts the UDP server.
 *
 * Returns once the UDP server task is running. ESP-IDF then deletes the main
 * task; the UDP server task keeps running on its own.
 *
 * @return None
 */
void app_main(void)
{
    // Set up the UART to the Tiva (needed before any drive command is sent)
    uart_link_init();

    // Initialize NVS (non-volatile storage), which the Wi-Fi driver uses for its settings.
    // If the partition is full or from an older format, erase it and try again.
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
      ESP_ERROR_CHECK(nvs_flash_erase());
      ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // Raise the Wi-Fi driver's log level if the project allows more detail
    if (CONFIG_LOG_MAXIMUM_LEVEL > CONFIG_LOG_DEFAULT_LEVEL) {
        esp_log_level_set("wifi", CONFIG_LOG_MAXIMUM_LEVEL);
    }

    // Connect to the Wi-Fi network; blocks until connected or out of retries
    ESP_LOGI(TAG, "ESP_WIFI_MODE_STA");
    wifi_init_sta();

    // Start the UDP server: 4096-byte stack, IPv4 (AF_INET), priority 5
    xTaskCreate(udp_server_task, "udp_server", 4096, (void*)AF_INET, 5, NULL);

    // Returning here is fine: the UDP server task keeps running
    
    
}
