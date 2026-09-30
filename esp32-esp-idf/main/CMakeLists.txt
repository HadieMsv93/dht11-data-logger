idf_component_register(SRCS "main.c"
                        INCLUDE_DIRS "include"
                        REQUIRES esp_event wifi SDcard dht11 rtc_sleep
                    )
