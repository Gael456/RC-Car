#include <stdio.h>
#include "wifi_ap.h"
#include "nvs_flash.h"
#include "esp_log.h"
#include "uart_link.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "main";

void app_main(void)
{
    uart_link_init();

    //Initialize NVS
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

    ESP_LOGI(TAG, "ESP_WIFI_MODE_STA");
    wifi_init_sta();
    
    while(1)
    {

        uart_link_send(6000,6000);

        vTaskDelay(pdMS_TO_TICKS(1000));


        uart_link_send(0,0);

        vTaskDelay(pdMS_TO_TICKS(1000));



        uart_link_send(1500,1500);

        vTaskDelay(pdMS_TO_TICKS(1000));

        


    }
}
