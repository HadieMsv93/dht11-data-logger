/*
 * File: FATFS_SD.c
 * Driver Name: [[ FATFS_SD SPI ]]
 * SW Layer:   MIDWARE
 * Author:     Khaled Magdy
 * -------------------------------------------
 * For More Information, Tutorials, etc.
 * Visit Website: www.DeepBlueMbedded.com
 */

#include "FATFS_SD.h"

#include "integer.h"

#include "main.h"

#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "driverlib/udma.h"
#include "driverlib/ssi.h"
#include "inc/hw_ssi.h"
#include "driverlib/interrupt.h"
#include "inc/hw_ints.h"



#ifndef PART_TM4C123GH6PM
#define PART_TM4C123GH6PM
#endif



#define TRUE  1
#define FALSE 0

#ifndef bool
#define bool BYTE
#endif

static volatile DSTATUS Stat = STA_NOINIT;  /* Disk Status */
uint16_t Timer1, Timer2; 		/* 1ms Timer Counters */
static uint8_t CardType; 		/* Type 0:MMC, 1:SDC, 2:Block addressing */
static uint8_t PowerFlag = 0;	/* Power flag */



/*************************************** SPI DMA ************************************************/
//SPI DMA FULL DUPLEX - use DMA to read / write
//EACH CLUSTER'S SIZE IS 512 BYTES
volatile uint8_t spi_dma_flag = FALSE;


//DMA SPI channel transfer complete interrupt service routine
//when define it instartup.c file, save 1 KBytes of RAM and increase speed of run
void SPI_DMATxRxCpltCallback(void)
{
  //what kind of UART Interrupt is happen
	uint32_t status;
	status = SSIIntStatus(SSI0_BASE, true);

	//clear Interrupt the flag
	SSIIntClear(SSI0_BASE, status);

	//RX and TX completion flag
	if((status & SSI_DMATX) | (status & SSI_DMARX))
	{
		spi_dma_flag = TRUE;
	}
}


//transmit and receive SPI DMA -> Interrupt when DMA is finished works
void SPI_DMA_Init(void)
{
  //enable peripheral clock for SSI and DMA and GPIOA of MOSI, MISO, CLK, Chip selct pins
  SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
  SysCtlPeripheralEnable(SYSCTL_PERIPH_SSI0);
  SysCtlPeripheralEnable(SYSCTL_PERIPH_UDMA);
  //Wait for these clocks is be ready
  while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOA));
  while(!SysCtlPeripheralReady(SYSCTL_PERIPH_SSI0));
  while(!SysCtlPeripheralReady(SYSCTL_PERIPH_UDMA));
  //Set pin map to SPI pins
  GPIOPinConfigure(GPIO_PA2_SSI0CLK);
  GPIOPinConfigure(GPIO_PA3_SSI0FSS);
  GPIOPinConfigure(GPIO_PA4_SSI0RX);
  GPIOPinConfigure(GPIO_PA5_SSI0TX);
  //Alternative function as SSI 
  GPIOPinTypeSSI(GPIO_PORTA_BASE, (GPIO_PIN_2 | GPIO_PIN_4 | GPIO_PIN_5));

  //chip select pin in master mode set as output
  GPIOPinTypeGPIOOutput(GPIO_PORTA_BASE, GPIO_PIN_3);
  //set High to deselect
  GPIOPinWrite(GPIO_PORTA_BASE, GPIO_PIN_3, GPIO_PIN_3);
  
  //configure SPI as Master and dual bus mode, 8 bit data length, clock source between 100KHz-400KHz
  SSIConfigSetExpClk(SSI0_BASE, SysCtlClockGet(), SSI_FRF_MOTO_MODE_0, SSI_MODE_MASTER, 400000, 8);
  
  //enable DMA
  uDMAEnable();
  //Configure DMA SPII TX & RX Channel
  //set DMA channel Transfer priority to high, not Alternate
  //RX
  uDMAChannelAttributeDisable(UDMA_CH10_SSI0RX, UDMA_ATTR_ALTSELECT);
  uDMAChannelAttributeEnable(UDMA_CH10_SSI0RX, UDMA_ATTR_HIGH_PRIORITY);
  //TX
  uDMAChannelAttributeDisable(UDMA_CH11_SSI0TX, UDMA_ATTR_ALTSELECT);
  uDMAChannelAttributeEnable(UDMA_CH11_SSI0TX, UDMA_ATTR_HIGH_PRIORITY);

  //set channel to 8 bit length, peripheral2memory, nonIncrement2Increment, 
  //RX
  uDMAChannelControlSet(UDMA_CH10_SSI0RX | UDMA_PRI_SELECT, 
                        UDMA_SIZE_8 | UDMA_SRC_INC_NONE | UDMA_DST_INC_8 | UDMA_ARB_4);
  //TX
  uDMAChannelControlSet(UDMA_CH11_SSI0TX | UDMA_PRI_SELECT, 
                        UDMA_SIZE_8 | UDMA_SRC_INC_NONE | UDMA_DST_INC_8 | UDMA_ARB_4);

  
  //set these functions when want to start transfering data
  //Transfer DMA channel
  //Enable DMA SPI Channels to Transfering Data

  
	//clear Interrupt the flag
	SSIIntClear(SSI0_BASE, SSI_DMATX);
	SSIIntClear(SSI0_BASE, SSI_DMARX);
  
  //when define it instartup.c file, save 1 KBytes of RAM and increase speed of run
  //Register DMA Completion ISR 
  //SSIIntRegister(SSI0_BASE, SPI_DMATxRxCpltCallback);
  //Enable DMA completion interrupt
  SSIIntEnable(SSI0_BASE, SSI_DMATX);
  SSIIntEnable(SSI0_BASE, SSI_DMARX);
  //Enable general interrupt
  IntEnable(INT_SSI0_TM4C123);

  //Enable SSI0 DMA for channel RX and TX
  SSIDMAEnable(SSI0_BASE, UDMA_CH10_SSI0RX | UDMA_CH11_SSI0TX);
  //Enable SPI / SSI
  SSIEnable(SSI0_BASE);
}




/********************************************************************************************************/

//-----[ SPI Functions ]-----

/* slave select */
static void SELECT(void)
{
  //set low to select
  GPIOPinWrite(GPIO_PORTA_BASE, GPIO_PIN_3, 0);
}

/* slave deselect */
static void DESELECT(void)
{
  //set High to deselect
  GPIOPinWrite(GPIO_PORTA_BASE, GPIO_PIN_3, GPIO_PIN_3);
}


/* SPI transmit a byte */

static void SPI_TxByte(uint8_t data)
{
  //send a data byte
  SSIDataPut(SSI0_BASE, (uint8_t)data);

}



/* SPI transmit buffer */
static void SPI_TxBuffer(uint8_t *buffer, uint16_t len)
{
  //set channel transfering configuration
  uDMAChannelTransferSet( UDMA_CH11_SSI0TX | UDMA_PRI_SELECT, 
                          UDMA_MODE_BASIC,
                          buffer,
                          (void *)(SSI0_BASE + SSI_O_DR),
                          len);
  //Enable DMA SPI Channel to Transfering Data
  uDMAChannelEnable(UDMA_CH11_SSI0TX);

	//wait for DMA Complition then wait for SPI TXE and then SPI BSY
	while(!spi_dma_flag);
	spi_dma_flag = FALSE;
}

/* SPI receive a byte */
static uint8_t SPI_RxByte(void)
{
  uint32_t data;

  //receive a 32 bit pointer of data
  SSIDataGet(SSI0_BASE, &data); 
  
  return (uint8_t)data;
}


/* SPI receive a byte via pointer */
static void SPI_RxBytePtr(uint8_t *buff)
{
  //set channel transfering configuration
  uDMAChannelTransferSet( UDMA_CH10_SSI0RX | UDMA_PRI_SELECT, 
                          UDMA_MODE_BASIC,
                          (void *)(SSI0_BASE + SSI_O_DR),
                          buff,
                          1);
  //Enable DMA SPI Channel to Transfering Data
  uDMAChannelEnable(UDMA_CH10_SSI0RX);

	//wait for DMA Complition then wait for SPI RXE and then SPI BSY
	while(!spi_dma_flag);
	spi_dma_flag = FALSE;
}

/********************************************************************************************/

//-----[ SD Card Functions ]-----

/* wait SD ready */
static uint8_t SD_ReadyWait(void)
{
  uint8_t res;
  /* timeout 500ms */
  Timer2 = 500;
  /* if SD goes ready, receives 0xFF */
  do {
    res = SPI_RxByte();
  } while ((res != 0xFF) && Timer2);
  return res;
}

/* power on */
static void SD_PowerOn(void)
{
  uint8_t args[6];
  uint32_t cnt = 0x1FFF;
  /* transmit bytes to wake up */
  DESELECT();
  for(int i = 0; i < 10; i++)
  {
    SPI_TxByte(0xFF);
  }
  /* slave select */
  SELECT();
  /* make idle state */
  args[0] = CMD0;   /* CMD0:GO_IDLE_STATE */
  args[1] = 0;
  args[2] = 0;
  args[3] = 0;
  args[4] = 0;
  args[5] = 0x95;
  SPI_TxBuffer(args, sizeof(args));
  /* wait response */
  while ((SPI_RxByte() != 0x01) && cnt)
  {
    cnt--;
  }
  DESELECT();
  SPI_TxByte(0XFF);
  PowerFlag = 1;
}

/* power off */
static void SD_PowerOff(void)
{
  PowerFlag = 0;
}

/* check power flag */
static uint8_t SD_CheckPower(void)
{
  return PowerFlag;
}

/* receive data block */
static bool SD_RxDataBlock(BYTE *buff, UINT len)
{
  uint8_t token;
  /* timeout 200ms */
  Timer1 = 200;
  /* loop until receive a response or timeout */
  do {
    token = SPI_RxByte();
  } while((token == 0xFF) && Timer1);
  /* invalid response */
  if(token != 0xFE) return FALSE;
  /* receive data */
  do {
    SPI_RxBytePtr(buff++);
  } while(len--);
  /* discard CRC */
  SPI_RxByte();
  SPI_RxByte();
  return TRUE;
}

/* transmit data block */
//#if _USE_WRITE == 1
static bool SD_TxDataBlock(const uint8_t *buff, BYTE token)
{
  uint8_t resp = 0;
  uint8_t i = 0;
  /* wait SD ready */
  if (SD_ReadyWait() != 0xFF) return FALSE;
  /* transmit token */
  SPI_TxByte(token);
  /* if it's not STOP token, transmit data */
  if (token != 0xFD)
  {
    SPI_TxBuffer((uint8_t*)buff, 512);
    /* discard CRC */
    SPI_RxByte();
    SPI_RxByte();
    /* receive response */
    while (i <= 64)
    {
      resp = SPI_RxByte();
      /* transmit 0x05 accepted */
      if ((resp & 0x1F) == 0x05) break;
      i++;
    }
    /* recv buffer clear */
    while (SPI_RxByte() == 0);
  }
  /* transmit 0x05 accepted */
  if ((resp & 0x1F) == 0x05) return TRUE;

  return FALSE;
}
//#endif /* _USE_WRITE */

/* transmit command */
static BYTE SD_SendCmd(BYTE cmd, uint32_t arg)
{
  uint8_t crc, res;
  /* wait SD ready */
  if (SD_ReadyWait() != 0xFF) return 0xFF;
  /* transmit command */
  SPI_TxByte(cmd);          /* Command */
  SPI_TxByte((uint8_t)(arg >> 24));   /* Argument[31..24] */
  SPI_TxByte((uint8_t)(arg >> 16));   /* Argument[23..16] */
  SPI_TxByte((uint8_t)(arg >> 8));  /* Argument[15..8] */
  SPI_TxByte((uint8_t)arg);       /* Argument[7..0] */
  /* prepare CRC */
  if(cmd == CMD0) crc = 0x95; /* CRC for CMD0(0) */
  else if(cmd == CMD8) crc = 0x87;  /* CRC for CMD8(0x1AA) */
  else crc = 1;
  /* transmit CRC */
  SPI_TxByte(crc);
  /* Skip a stuff byte when STOP_TRANSMISSION */
  if (cmd == CMD12) SPI_RxByte();
  /* receive response */
  uint8_t n = 10;
  do {
    res = SPI_RxByte();
  } while ((res & 0x80) && --n);

  return res;
}

//-----[ user_diskio.c Functions ]-----

/* initialize SD */
DSTATUS SD_disk_initialize(BYTE drv)
{
  uint8_t n, type, ocr[4];
  /* single drive, drv should be 0 */
  if(drv) return STA_NOINIT;
  /* no disk */
  if(Stat & STA_NODISK) return Stat;
  /* power on */
  SD_PowerOn();
  /* slave select */
  SELECT();
  /* check disk type */
  type = 0;
  /* send GO_IDLE_STATE command */
  if (SD_SendCmd(CMD0, 0) == 1)
  {
    /* timeout 1 sec */
    Timer1 = 1000;
    /* SDC V2+ accept CMD8 command, http://elm-chan.org/docs/mmc/mmc_e.html */
    if (SD_SendCmd(CMD8, 0x1AA) == 1)
    {
      /* operation condition register */
      for (n = 0; n < 4; n++)
      {
        ocr[n] = SPI_RxByte();
      }
      /* voltage range 2.7-3.6V */
      if (ocr[2] == 0x01 && ocr[3] == 0xAA)
      {
        /* ACMD41 with HCS bit */
        do {
          if (SD_SendCmd(CMD55, 0) <= 1 && SD_SendCmd(CMD41, 1UL << 30) == 0) break;
        } while (Timer1);

        /* READ_OCR */
        if (Timer1 && SD_SendCmd(CMD58, 0) == 0)
        {
          /* Check CCS bit */
          for (n = 0; n < 4; n++)
          {
            ocr[n] = SPI_RxByte();
          }

          /* SDv2 (HC or SC) */
          type = (ocr[0] & 0x40) ? CT_SD2 | CT_BLOCK : CT_SD2;
        }
      }
    }
    else
    {
      /* SDC V1 or MMC */
      type = (SD_SendCmd(CMD55, 0) <= 1 && SD_SendCmd(CMD41, 0) <= 1) ? CT_SD1 : CT_MMC;
      do
      {
        if (type == CT_SD1)
        {
          if (SD_SendCmd(CMD55, 0) <= 1 && SD_SendCmd(CMD41, 0) == 0) break; /* ACMD41 */
        }
        else
        {
          if (SD_SendCmd(CMD1, 0) == 0) break; /* CMD1 */
        }
      } while (Timer1);
      /* SET_BLOCKLEN */
      if (!Timer1 || SD_SendCmd(CMD16, 512) != 0) type = 0;
    }
  }
  CardType = type;
  /* Idle */
  DESELECT();
  SPI_RxByte();
  /* Clear STA_NOINIT */
  if (type)
  {
    Stat &= ~STA_NOINIT;
  }
  else
  {
    /* Initialization failed */
    SD_PowerOff();
  }
  return Stat;
}

/* return disk status */
DSTATUS SD_disk_status(BYTE drv)
{
  if (drv) return STA_NOINIT;
  return Stat;
}

/* read sector */
DRESULT SD_disk_read(BYTE pdrv, BYTE* buff, DWORD sector, UINT count)
{
  /* pdrv should be 0 */
  if (pdrv || !count) return RES_PARERR;

  /* no disk */
  if (Stat & STA_NOINIT) return RES_NOTRDY;

  /* convert to byte address */
  if (!(CardType & CT_SD2)) sector *= 512;

  SELECT();

  if (count == 1)
  {
    /* READ_SINGLE_BLOCK */
    if ((SD_SendCmd(CMD17, sector) == 0) && SD_RxDataBlock(buff, 512)) count = 0;
  }
  else
  {
    /* READ_MULTIPLE_BLOCK */
    if (SD_SendCmd(CMD18, sector) == 0)
    {
      do {
        if (!SD_RxDataBlock(buff, 512)) break;
        buff += 512;
      } while (--count);

      /* STOP_TRANSMISSION */
      SD_SendCmd(CMD12, 0);
    }
  }

  /* Idle */
  DESELECT();
  SPI_RxByte();

  return count ? RES_ERROR : RES_OK;
}

/* write sector */
//#if _USE_WRITE == 1
DRESULT SD_disk_write(BYTE pdrv, const BYTE* buff, DWORD sector, UINT count)
{
  /* pdrv should be 0 */
  if (pdrv || !count) return RES_PARERR;

  /* no disk */
  if (Stat & STA_NOINIT) return RES_NOTRDY;

  /* write protection */
  if (Stat & STA_PROTECT) return RES_WRPRT;

  /* convert to byte address */
  if (!(CardType & CT_SD2)) sector *= 512;

  SELECT();

  if (count == 1)
  {
    /* WRITE_BLOCK */
    if ((SD_SendCmd(CMD24, sector) == 0) && SD_TxDataBlock(buff, 0xFE))
      count = 0;
  }
  else
  {
    /* WRITE_MULTIPLE_BLOCK */
    if (CardType & CT_SD1)
    {
      SD_SendCmd(CMD55, 0);
      SD_SendCmd(CMD23, count); /* ACMD23 */
    }

    if (SD_SendCmd(CMD25, sector) == 0)
    {
      do {
        if(!SD_TxDataBlock(buff, 0xFC)) break;
        buff += 512;
      } while (--count);

      /* STOP_TRAN token */
      if(!SD_TxDataBlock(0, 0xFD))
      {
        count = 1;
      }
    }
  }

  /* Idle */
  DESELECT();
  SPI_RxByte();

  return count ? RES_ERROR : RES_OK;
}
//#endif /* _USE_WRITE */

/* ioctl */
DRESULT SD_disk_ioctl(BYTE drv, BYTE ctrl, void *buff)
{
  DRESULT res;
  uint8_t n, csd[16], *ptr = buff;
  WORD csize;

  /* pdrv should be 0 */
  if (drv) return RES_PARERR;
  res = RES_ERROR;

  if (ctrl == CTRL_POWER)
  {
    switch (*ptr)
    {
    case 0:
      SD_PowerOff();    /* Power Off */
      res = RES_OK;
      break;
    case 1:
      SD_PowerOn();   /* Power On */
      res = RES_OK;
      break;
    case 2:
      *(ptr + 1) = SD_CheckPower();
      res = RES_OK;   /* Power Check */
      break;
    default:
      res = RES_PARERR;
    }
  }
  else
  {
    /* no disk */
    if (Stat & STA_NOINIT){
    	return RES_NOTRDY;
    }
    SELECT();
    switch (ctrl)
    {
    case GET_SECTOR_COUNT:
      /* SEND_CSD */
      if ((SD_SendCmd(CMD9, 0) == 0) && SD_RxDataBlock(csd, 16))
      {
        if ((csd[0] >> 6) == 1)
        {
          /* SDC V2 */
          csize = csd[9] + ((WORD) csd[8] << 8) + 1;
          *(DWORD*) buff = (DWORD) csize << 10;
        }
        else
        {
          /* MMC or SDC V1 */
          n = (csd[5] & 15) + ((csd[10] & 128) >> 7) + ((csd[9] & 3) << 1) + 2;
          csize = (csd[8] >> 6) + ((WORD) csd[7] << 2) + ((WORD) (csd[6] & 3) << 10) + 1;
          *(DWORD*) buff = (DWORD) csize << (n - 9);
        }
        res = RES_OK;
      }
      break;
    case GET_SECTOR_SIZE:
      *(WORD*) buff = 512;
      res = RES_OK;
      break;
    case CTRL_SYNC:
      if (SD_ReadyWait() == 0xFF) res = RES_OK;
      break;
    case MMC_GET_CSD:
      /* SEND_CSD */
      if (SD_SendCmd(CMD9, 0) == 0 && SD_RxDataBlock(ptr, 16)) res = RES_OK;
      break;
    case MMC_GET_CID:
      /* SEND_CID */
      if (SD_SendCmd(CMD10, 0) == 0 && SD_RxDataBlock(ptr, 16)) res = RES_OK;
      break;
    case MMC_GET_OCR:
      /* READ_OCR */
      if (SD_SendCmd(CMD58, 0) == 0)
      {
        for (n = 0; n < 4; n++)
        {
          *ptr++ = SPI_RxByte();
        }
        res = RES_OK;
      }
    default:
      res = RES_PARERR;
    }
    DESELECT();
    SPI_RxByte();
  }
  return res;
}



//get timestamp
/* Returns packed FatFs timestamp (Year, Month, Day, Hour, Min, Sec) */
DWORD get_fattime(void)
{
  /* If you have a real RTC, convert time to DWORD format here. */
  /* Return a dummy timestamp if no RTC: 2026-01-01 00:00:00 */
  return ((DWORD)(2026 - 1980) << 25) | ((DWORD)1 << 21) | ((DWORD)1 << 16)
         | ((DWORD)0 << 11) | ((DWORD)0 << 5) | ((DWORD)0 >> 1);

}