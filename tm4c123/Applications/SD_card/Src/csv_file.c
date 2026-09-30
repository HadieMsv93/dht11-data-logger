/*
 * csv_file.c
 *
 *  Created on: Jul 1, 2026
 *      Author: hadie
 */



#include "main.h"

#include "ff.h"
#include <stdio.h>
#include <string.h>

#include "FATFS_SD.h"


//FA_APPEND in older version of FATFS
#ifndef FA_APPEND
#define FA_APPEND		0x30
#endif

//FatFs functions
FATFS 	fatfs;
FIL 	file;
FRESULT	fat_result;





//SD card mount and create a csv file
void CSVFile_MountCreate(void)
{
	//transmit and receive SPI DMA -> Interrupt when DMA is finished works
	SPI_DMA_Init();

	//mount SD card
	fat_result = f_mount(0, &fatfs);
	//check if an error occure
	if(fat_result != FR_OK)
	{
		//ERROR Handling
		while(1)
		{

		}
	}

	//open or create the CSV file
	//FA_OPEN_ALWAYS | FA_WRITE -> if FA_OPEN_ALWAYS : doesn't exist
	//FA_OPEN_APPEND | FA_WRITE -> Append to the existed file
	fat_result = f_open(&file, "datalog.csv", (FA_OPEN_ALWAYS | FA_WRITE));

	//if file is new : size 0 -> write the CSV header
	//Timestam, temprature, humidity \n
	if(f_size(&file) == 0)
	{
		f_printf(&file, "TimeStamp, Temprature_c, Humidity_pct\n");
	}

	//close the file after initializing
	f_close(&file);
}



//in while (1) loop
//write data on csv file
void CSVFile_WriteData(char * timestamp, float temprature, float humidity)
{
	char data_buffer[45];
	UINT bw;

	sprintf(data_buffer, "%s,%.1f,%.1f\n", timestamp, temprature, humidity);

	//open file in write/append mode
	//in FATFS older version do not declear FA_APPEND flag -> declear it manually
	fat_result = f_open(&file, "datalog.csv", (FA_APPEND | FA_WRITE));
	//check fat_result is ok
	if(fat_result == FR_OK)
	{
		f_write(&file, data_buffer, strlen(data_buffer), &bw);
		//flush data on SD card
		f_sync(&file);
		//close the file
		f_close(&file);
	}

}


//unmount SD Card
void CSVFile_UnmountClose()
{
	f_close(&file);
	f_mount(0, NULL);
}
