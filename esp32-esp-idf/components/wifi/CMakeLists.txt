idf_component_register( SRCS "wifi_sta.c" "googlesheet.c" "adafruitBroker.c"
                        INCLUDE_DIRS "include"
                        REQUIRES nvs_flash main
                        PRIV_REQUIRES esp_netif esp_wifi esp_http_client mqtt esp_event
                    )