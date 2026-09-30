
#include <stdio.h>
#include <string.h>

#include "esp_log.h"

#include "sdmmc_cmd.h"
#include "esp_vfs_fat.h"
#include "driver/sdmmc_host.h"
#include "driver/sdspi_host.h"
#include "driver/spi_master.h"
#include "driver/spi_common.h"
#include "hal/spi_types.h"
#include "driver/gpio.h"
#include "ff.h"

#include "sdCard.h"



//SD CARD
#define SDCARD_SPI_CS_PIN       GPIO_NUM_5
#define SDCARD_SPI_SCLK_PIN     GPIO_NUM_14
#define SDCARD_SPI_MISO_PIN     GPIO_NUM_12
#define SDCARD_SPI_MOSI_PIN     GPIO_NUM_13



//TAG
static const char* TAG = "SD_CARD_CSV";

//file information
//SD CARD MOUNT PATH
static const char* SD_MOUNT_DIR = "/sd";
static const char* SD_FILE_PATH = "/sd/datalog.csv";

//SPI Handle
spi_device_handle_t spi_handle;
//SD Card on SPI Bus
sdspi_dev_handle_t sdspi_host;
//card information
sdmmc_card_t *card;




//SD card mount and create a csv file
void CSVFile_MountCreate(void)
{
    esp_err_t check_error;

    //Configure SD Card with SPI, because of needed rate of sending DHT data

    //SD Card parameters as a SPI slave Device -> host_id = default : spi2
    sdspi_device_config_t sd_config = SDSPI_DEVICE_CONFIG_DEFAULT();
    sd_config.gpio_cs   = SDCARD_SPI_CS_PIN;

    //Configure SPI Bus
    //default parameters for SD Card SPI Bus 
    check_error = sdspi_host_init_device(&sd_config, &sdspi_host);

    if(check_error != ESP_OK)
    {
        ESP_LOGE(TAG, "Initialization of SD Card on SPI Bus is failed, cause of memory allocation or SPI's parameters!");
    }

    //spi_bus_config_t -> spi_bus_initialize
    spi_bus_config_t spi_bus;
    spi_bus.mosi_io_num     = SDCARD_SPI_MOSI_PIN;
    spi_bus.miso_io_num     = SDCARD_SPI_MISO_PIN;
    spi_bus.quadwp_io_num   = -1;
    spi_bus.quadhd_io_num   = -1;
    spi_bus.max_transfer_sz = 4092;
    
    check_error = spi_bus_initialize(sd_config.host_id, &spi_bus, SPI_DMA_CH_AUTO);

    if(check_error != ESP_OK)
    {
        if(check_error == ESP_ERR_NOT_FOUND)
        {
            ESP_LOGE(TAG, "Initialization of SPI Bus is failed, DMA channel is not found!");
        }
        else
        {
            ESP_LOGE(TAG, "Initialization of SPI Bus is failed, maybe not available enough memory or configuration!");
        }
    }

    ESP_LOGI(TAG, "SD Card on SPI Bus is initialized!");

    //do not need to set the slave device characteristics : spi_device_interface_config_t -> spi_bus_add_device
   //do not need to use transfer data via SPI DMA Channel and complition Interrupt
   //spi_transaction_t, spi_device_transmit, ISR function : void IRAM_ATTR spi_post_transfer_callback(spi_transaction_t *trans)
    // uint8_t *tx_buf = heap_caps_malloc(64, MALLOC_CAP_DMA);,   uint8_t *rx_buf = heap_caps_malloc(64, MALLOC_CAP_DMA);
   // memset(tx_buf, 0xA5, 64);, spi_device_queue_trans(spi_handle, &trans, portMAX_DELAY))

    //Configure vertual file system
    esp_vfs_fat_mount_config_t vfs_config = VFS_FAT_MOUNT_DEFAULT_CONFIG();
    vfs_config.format_if_mount_failed   = false;
    vfs_config.max_files                = 2;
    vfs_config.allocation_unit_size     = 8 * 512;

    //mount SD Card
    sdmmc_host_t sd_host = SDSPI_HOST_DEFAULT();

    //virtual file system and mount FATFS on SD card
    //mount SD Card -> set the path, sd card state, spi device configuration, mont fatfs file, get information card
    check_error = esp_vfs_fat_sdspi_mount(SD_MOUNT_DIR, &sd_host, &sd_config, &vfs_config, &card);

    if(check_error != ESP_OK)
    {
        if(check_error == ESP_ERR_INVALID_STATE)
        {
            ESP_LOGE(TAG, "To get FAT file system, esp_vfs_fat_sdmmc_mount is already called!");
        }
        else if(check_error == ESP_FAIL)
        {
            ESP_LOGE(TAG, "To get FAT file system, the partition can not be found!");
        }
        else
        {
            ESP_LOGE(TAG, "FAT file system can not be mount on SD Card! the cause is %s", check_error);
        }
    }

    ESP_LOGI(TAG, "SD Card is mounted!");
    sdmmc_card_print_info(stdout, card);
    
    //set address of creating a csv file
    FIL file_log;
    FRESULT file_result;
    //check if log file does not exist 
    //once : set the header
    file_result = f_open(&file_log, SD_FILE_PATH, FA_OPEN_APPEND | FA_WRITE);
    if(file_result != FR_EXIST)
    {
        file_result = f_open(&file_log, SD_FILE_PATH, FA_CREATE_NEW | FA_WRITE);
        if(file_result == FR_OK)
        {
            //send a header of data to the csv file
            f_printf(&file_log, "TimeStamp, Temprature_c, Humidity_pct\n");
            //close the file
            f_close(&file_log);
        }
    }
    else
    {
        //close the file
        f_close(&file_log);
    } 
}


//in while (1) loop
//write data on csv file
void CSVFile_WriteData(char * timestamp, float temprature, float humidity)
{
    //open the csv file tp append data
    FIL file_log;
    FRESULT file_result;
    //append data to the file
    file_result = f_open(&file_log, SD_FILE_PATH, FA_OPEN_APPEND | FA_WRITE);
    //check the file is created
    if(file_result != FR_EXIST)
    {
        ESP_LOGE(TAG, "The file is not created! please mount the SD Card first!");
        return;
    }
    else if(file_result == FR_OK)
    {
        //write ( append ) the string in the csv file 
        f_printf(&file_log, "%s,%.1f,%.1f\n", timestamp, temprature, humidity);
        //flush cached data on sd card
        f_sync(&file_log);
        //close the file
        f_close(&file_log);

        ESP_LOGI(TAG, "Data logged to CSV: Timestamp=%lld, T=%.1f, H=%.1f", timestamp, temprature, humidity);
    }
    else
    {
        ESP_LOGE(TAG, "Failed to open the CSV file!");
        return;
    }

}


//unmount SD Card
void CSVFile_UnmountClose(void)
{
    //unmount the SD Card must be at first
    esp_vfs_fat_sdcard_unmount(SD_MOUNT_DIR, card);
    //free the SPI Bus 
    spi_bus_free(SPI2_HOST);
}




