/*
 * csv_file.h
 *
 *  Created on: Jul 1, 2026
 *      Author: hadie
 */

#ifndef SD_CARD_INC_CSV_FILE_H_
#define SD_CARD_INC_CSV_FILE_H_





//SD card mount and create a csv file
void CSVFile_MountCreate(void);



//in while (1) loop
//write data on csv file
void CSVFile_WriteData(char * timestamp, float temprature, float humidity);


//unmount SD Card
void CSVFile_UnmountClose(void);




#endif /* SD_CARD_INC_CSV_FILE_H_ */
