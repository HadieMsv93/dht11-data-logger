

#include <string.h>

#include "diskio.h"
#include "FATFS_SD.h"


/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/

/* Private variables ---------------------------------------------------------*/
/* Disk status */
static volatile DSTATUS Stat = STA_NOINIT;




/**
  * @brief  Initializes a Drive
  * @param  pdrv: Physical drive number (0..)
  * @retval DSTATUS: Operation status
  */

DSTATUS disk_initialize (BYTE pdrv)
{
  /* USER CODE BEGIN INIT */
    return SD_disk_initialize(pdrv);
  /* USER CODE END INIT */
}

/**
  * @brief  Gets Disk Status
  * @param  pdrv: Physical drive number (0..)
  * @retval DSTATUS: Operation status
  */

DSTATUS disk_status (BYTE pdrv)
{
  
    return SD_disk_status(pdrv);
  
}

/**
  * @brief  Reads Sector(s)
  * @param  pdrv: Physical drive number (0..)
  * @param  *buff: Data buffer to store read data
  * @param  sector: Sector address (LBA)
  * @param  count: Number of sectors to read (1..128)
  * @retval DRESULT: Operation result
  */

DRESULT disk_read (BYTE pdrv, BYTE*buff, DWORD sector, BYTE count)
{
  
    return SD_disk_read(pdrv, buff, sector, count);
  
}

/**
  * @brief  Writes Sector(s)
  * @param  pdrv: Physical drive number (0..)
  * @param  *buff: Data to be written
  * @param  sector: Sector address (LBA)
  * @param  count: Number of sectors to write (1..128)
  * @retval DRESULT: Operation result
  */

DRESULT disk_write (BYTE pdrv, const BYTE* buff, DWORD sector, BYTE count)
{

    return SD_disk_write(pdrv, buff, sector, count);
  
}

/**
  * @brief  I/O control operation
  * @param  pdrv: Physical drive number (0..)
  * @param  cmd: Control code
  * @param  *buff: Buffer to send/receive control data
  * @retval DRESULT: Operation result
  */

DRESULT disk_ioctl (BYTE pdrv, BYTE cmd, void* buff)
{
  
    return SD_disk_ioctl(pdrv, cmd, buff);
  
}

