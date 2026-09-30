#ifndef _SD_CARD_H_
#define _SD_CARD_H_



//SD card mount and create a csv file
void CSVFile_MountCreate(void);


//in while (1) loop
//write data on csv file
void CSVFile_WriteData(char * timestamp, float temprature, float humidity);


//unmount SD Card
void CSVFile_UnmountClose(void);




#endif