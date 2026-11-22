from machine import SPI, Pin
import os
from sdcard import SDCard


#SPI PIN
SPI_SCK_PIN =  18
SPI_MOSI_PIN = 19
SPI_MISO_PIN = 16
SPI_CS_PIN = 17

#SD CARD MOUNT PATH
SD_MOUNT_DIR = "/sd"
SD_FILE_PATH = "/sd/datalog.csv"


class sd_spi:

    def __init__(self):

        #SD card mount and create a csv file
        # 1. Initialize SPI peripheral (SPI0)
        self.spi = SPI(
            0,
            baudrate=100000,
            polarity=0,
            phase=0,
            bits=8,
            firstbit=SPI.MSB,
            sck=Pin(SPI_SCK_PIN),
            mosi=Pin(SPI_MOSI_PIN),
            miso=Pin(SPI_MISO_PIN)
        )

        # 2. Initialize Chip Select (CS) pin as output in master mode and high to unselect
        self.cs = Pin(SPI_CS_PIN, Pin.OUT, value=1)

        # 3. Initialize the SD card driver
        self.sd = SDCard(self.spi, self.cs)

        # 4. Create a virtual filesystem mount point and mount the SD card
        self.vfs = os.VfsFat(self.sd)
        os.mount(self.vfs, SD_MOUNT_DIR)

        #create the CSV file
        with open(SD_FILE_PATH, "w") as file:
            file.write("TimeStamp, Temprature_c, Humidity_pct\n")
            #close the file after initializing
            file.close()

        


    #write data on csv file
    def CSVFile_WriteData(self, timestamp, temprature, humidity) :
        # 5. Write data to a text file on the SD card
        with open(SD_FILE_PATH, "a") as file:
            txt = f"{timestamp}, {temprature: .1f}, {humidity: .1f}\n"
            file.write(txt)
            file.close()



    #unmount SD Card
    def CSVFile_UnmountClose(self) :
        os.umount(SD_MOUNT_DIR)

