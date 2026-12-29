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

    def __init__(self, spi_id=0, spi_miso=SPI_MISO_PIN, spi_mosi=SPI_MOSI_PIN, spi_sck=SPI_SCK_PIN, spi_cs=SPI_CS_PIN, spi_baudrate=100000, 
                 sd_directory=SD_MOUNT_DIR, sd_file=SD_FILE_PATH):

        self.spi_id = spi_id
        self.spi_miso = spi_miso
        self.spi_mosi = spi_mosi
        self.spi_sck = spi_sck
        self.spi_baudrate = spi_baudrate

        #SD card mount and create a csv file
        #SPI class
        # Initialize SPI peripheral (SPI0)
        self.spi = SPI(self.spi_id, baudrate=self.spi_baudrate,polarity=0,phase=0,bits=8,firstbit=SPI.MSB,sck=Pin(spi_sck),mosi=Pin(self.spi_mosi),miso=Pin(self.spi_miso))
        self.cs = Pin(spi_cs, Pin.OUT)

        # 3. Initialize the SD card driver
        self.sd = SDCard(self.spi, self.cs, self.spi_baudrate)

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

