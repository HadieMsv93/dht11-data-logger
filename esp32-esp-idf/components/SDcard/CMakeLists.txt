idf_component_register(SRCS "sdCard.c"
                        INCLUDE_DIRS "include"
                        PRIV_REQUIRES esp_driver_spi esp_driver_sdspi fatfs esp_driver_sdmmc
                    )