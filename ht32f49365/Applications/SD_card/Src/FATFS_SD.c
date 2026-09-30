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

#define TRUE  1
#define FALSE 0
#define bool BYTE

static volatile DSTATUS Stat = STA_NOINIT;  /* Disk Status */
uint16_t Timer1, Timer2; 		/* 1ms Timer Counters */
static uint8_t CardType; 		/* Type 0:MMC, 1:SDC, 2:Block addressing */
static uint8_t PowerFlag = 0;	/* Power flag */



//SPI typedef struct
spi_init_type spi_InitStruct;
//DMA SPI CHANNEL 1 : TX, CHANNEL 2 : RX
dma_init_type dma_InitStruct;


//SPI DMA FULL DUPLEX - use DMA to read / write
//EACH CLUSTER'S SIZE IS 512 BYTES
volatile uint8_t spi_dma_flag = FALSE;


//DMA_SPI1_TX complete
void DMA1_Channel3_IRQHandler(void)
{
	if(dma_interrupt_flag_get(DMA1_FDT3_FLAG))
	{
		spi_dma_flag = TRUE;

    //clear DMA complete SPI Transfer flag
    dma_flag_clear(DMA1_FDT3_FLAG);
    //sure to desable DMA1 SPI1 TX
    spi_i2s_dma_transmitter_enable(SPI1, FALSE);
	}
}

//DMA_SPI1_RX complete
void DMA1_Channel2_IRQHandler(void)
{
  if(dma_interrupt_flag_get(DMA1_FDT2_FLAG))
	{
		spi_dma_flag = TRUE;

    //clear DMA complete SPI Receive flag
    dma_flag_clear(DMA1_FDT2_FLAG);
    //sure to desable DMA1 SPI1 TX
    spi_i2s_dma_receiver_enable(SPI1, FALSE);
	}
}

//-----[ SPI Functions ]-----


//FATFS SD card
//initialize SD card SPI
void SDCard_SPI_Init(void)
{
  //GPIO Initialize CS, MOSI, MISO, SCK pins
  //enable clock of GPIOA
  crm_periph_clock_enable(CRM_GPIOA_PERIPH_CLOCK, TRUE);
  //GPIO typedef struct
  gpio_init_type gpio_InitStruct;
  //SPI1
  //chip select of sd card gpio pin : PA4
  //SCK : PA5 : mux
  gpio_InitStruct.gpio_pins = GPIO_PINS_5;
  gpio_InitStruct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
  gpio_InitStruct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
  gpio_InitStruct.gpio_mode = GPIO_MODE_MUX;
  gpio_init(GPIOA, &gpio_InitStruct);

  //MOSI : PA7 : MUX
  gpio_InitStruct.gpio_pins = GPIO_PINS_7;
  gpio_InitStruct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
  gpio_InitStruct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
  gpio_InitStruct.gpio_mode = GPIO_MODE_MUX;
  gpio_init(GPIOA, &gpio_InitStruct);
  
  //MISO : PA6 : input
  gpio_InitStruct.gpio_pins = GPIO_PINS_6;
  gpio_InitStruct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
  gpio_InitStruct.gpio_mode = GPIO_MODE_INPUT;
  gpio_init(GPIOA, &gpio_InitStruct);

  //SD card ship select pin : output
  gpio_InitStruct.gpio_pins = SD_CS_PIN;
  gpio_InitStruct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
  gpio_InitStruct.gpio_pull = GPIO_PULL_NONE;
  gpio_InitStruct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
  gpio_InitStruct.gpio_mode = GPIO_MODE_OUTPUT;
  gpio_init(SD_CS_PORT, &gpio_InitStruct);

  //DMA SPI TX & RX
  //Enable DMA1 clock 
  crm_periph_clock_enable(CRM_DMA1_PERIPH_CLOCK, TRUE);

  /* use dma1_channel3 as spi1 transmit channel */
  dma_reset(DMA1_CHANNEL3);
  dma_default_para_init(&dma_InitStruct);
  //set the peripheral and memory addresses
  dma_InitStruct.peripheral_base_addr   = (uint32_t)&(SPI1->dt);
  //dma_InitStruct.memory_base_addr     = (uint32_t)tx_buffer;
  //configure amount of data to be transfered up to 65535 bytes
  //dma_InitStruct.buffer_size = BUFFER_SIZE;
  //configure channel setting
  dma_InitStruct.direction              = DMA_DIR_PERIPHERAL_TO_MEMORY;
  dma_InitStruct.peripheral_inc_enable  = FALSE;
  dma_InitStruct.memory_inc_enable      = TRUE;
  dma_InitStruct.peripheral_data_width  = DMA_PERIPHERAL_DATA_WIDTH_BYTE;
  dma_InitStruct.memory_data_width      = DMA_MEMORY_DATA_WIDTH_BYTE;
  dma_InitStruct.loop_mode_enable       = FALSE;
  //channel priority
  dma_InitStruct.priority               = DMA_PRIORITY_MEDIUM;

  dma_init(DMA1_CHANNEL3, &dma_InitStruct);

  //enable interrupt and set priority
  nvic_priority_group_config(NVIC_PRIORITY_GROUP_3);
  nvic_irq_enable(DMA1_Channel3_IRQn, 0, 0);
  nvic_irq_enable(DMA1_Channel2_IRQn, 0, 0);

  //enable DMA channel complete interrupt
  dma_interrupt_enable(DMA1_CHANNEL3, DMA_FDT_INT, TRUE);
  dma_flexible_config(DMA1, FLEX_CHANNEL3, DMA_FLEXIBLE_SPI1_TX);

  //DMA1 CHANNEL2 : SPI1 RX
  dma_reset(DMA1_CHANNEL2);
  dma_default_para_init(&dma_InitStruct);
  //set the peripheral and memory addresses
  dma_InitStruct.peripheral_base_addr   = (uint32_t)&(SPI1->dt);
  //dma_InitStruct.memory_base_addr     = (uint32_t)Rx_buffer;
  //configure amount of data to be transfered up to 65535 bytes
  //dma_InitStruct.buffer_size = BUFFER_SIZE;
  //configure channel setting
  dma_InitStruct.direction              = DMA_DIR_MEMORY_TO_PERIPHERAL;
  dma_InitStruct.peripheral_inc_enable  = FALSE;
  dma_InitStruct.memory_inc_enable      = TRUE;
  dma_InitStruct.peripheral_data_width  = DMA_PERIPHERAL_DATA_WIDTH_BYTE;
  dma_InitStruct.memory_data_width      = DMA_MEMORY_DATA_WIDTH_BYTE;
  dma_InitStruct.loop_mode_enable       = FALSE;
  //channel priority
  dma_InitStruct.priority               = DMA_PRIORITY_MEDIUM;

  dma_init(DMA1_CHANNEL2, &dma_InitStruct);
  //enable DMA channel complete interrupt
  dma_interrupt_enable(DMA1_CHANNEL2, DMA_FDT_INT, TRUE);
  dma_flexible_config(DMA1, FLEX_CHANNEL2, DMA_FLEXIBLE_SPI1_RX);


  //spi1 init
  //enable spi peripheral clock
  crm_periph_clock_enable(CRM_SPI1_PERIPH_CLOCK, TRUE);
  spi_InitStruct.transmission_mode      = SPI_TRANSMIT_FULL_DUPLEX;
  spi_InitStruct.master_slave_mode      = SPI_MODE_MASTER;
  spi_InitStruct.mclk_freq_division     = SPI_MCLK_DIV_32;
  spi_InitStruct.first_bit_transmission = SPI_FIRST_BIT_MSB;
  spi_InitStruct.frame_bit_num          = SPI_FRAME_8BIT;
  spi_InitStruct.clock_polarity         = SPI_CLOCK_POLARITY_LOW;
  spi_InitStruct.clock_phase            = SPI_CLOCK_PHASE_1EDGE;
  spi_InitStruct.cs_mode_selection      = SPI_CS_SOFTWARE_MODE;
  spi_init(SPI1, &spi_InitStruct);

  /* use dma transmit and receive */
  spi_i2s_dma_transmitter_enable(SPI1, TRUE);
  spi_i2s_dma_receiver_enable(SPI1, TRUE);

  spi_enable(SPI1, TRUE);

}


/* slave select */
static void SELECT(void)
{
  gpio_bits_reset(SD_CS_PORT, SD_CS_PIN);
}

/* slave deselect */
static void DESELECT(void)
{
  gpio_bits_set(SD_CS_PORT, SD_CS_PIN);
}


/* SPI transmit a byte */

static void SPI_TxByte(uint8_t data)
{
  //wait for empty transmit buffer
  while(!spi_i2s_flag_get(SPI1, SPI_I2S_TDBE_FLAG));
  spi_i2s_data_transmit(SPI1,(uint16_t)data);
  
}



/* SPI transmit buffer */
static void SPI_TxBuffer(uint8_t *buffer, uint16_t len)
{
  //set DMA transmit buffer -> reinitialize DMA
  dma_InitStruct.memory_base_addr     = (uint32_t)&buffer[0];
  //configure amount of data to be transfered
  dma_InitStruct.buffer_size = len;
  
  dma_init(DMA1_CHANNEL3, &dma_InitStruct);

  spi_i2s_dma_transmitter_enable(SPI1, TRUE);

	//wait for DMA Complition then wait for SPI TXE and then SPI BSY
	while(!spi_dma_flag);
  while(!spi_i2s_flag_get(SPI1, SPI_I2S_BF_FLAG));
  //Clear Busyflag
  spi_i2s_flag_clear(SPI1, SPI_I2S_BF_FLAG);
	spi_dma_flag = FALSE;
}

/* SPI receive a byte */
static uint8_t SPI_RxByte(void)
{
  uint8_t data;
  
  while(!spi_i2s_flag_get(SPI1, SPI_I2S_RDBF_FLAG));
  
  data = (uint8_t)spi_i2s_data_receive(SPI1);

  //Clear received buffer full flag
  spi_i2s_flag_clear(SPI1, SPI_I2S_RDBF_FLAG);

  return data;
}


/* SPI receive a byte via pointer */
static void SPI_RxBytePtr(uint8_t *buff)
{
  //set DMA received buffer -> reinitialize DMA
  dma_InitStruct.memory_base_addr     = (uint32_t)&buff[0];
  //configure amount of data to be transfered -> SD_RxDataBlock receive bytely
  dma_InitStruct.buffer_size = 1;
  
  dma_init(DMA1_CHANNEL2, &dma_InitStruct);
  spi_i2s_dma_receiver_enable(SPI1, TRUE);

	//wait for DMA Complition then wait for SPI RXE and then SPI BSY
	while(!spi_dma_flag);
  while(!spi_i2s_flag_get(SPI1, SPI_I2S_BF_FLAG));
  //Clear Busyflag
  spi_i2s_flag_clear(SPI1, SPI_I2S_BF_FLAG);
	spi_dma_flag = FALSE;
}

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
  uint8_t resp;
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
