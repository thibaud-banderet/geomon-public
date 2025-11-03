#!/bin/bash

# Thibaud Banderet

# This script "GM_SCRIPT.sh" is a GEOMON GM_BASE_STATION
# It has to be archived in "GM_SCRIPT.tar.gz" and put in a GEOMON FTP directory
# Downloaded by GM_BASE_STATION in its "/home/debian/gm_temp"
# there, it is uncompressed and executed within a maximum execution time of 30s

# This script deliberately uses old paths (BBB V1.73)
# Because it is meant to update the bootloader of that version
# In order to avoid having to press the boot button when flashing a newer BBB version

RESULT_FILE=/home/ubuntu/GM_SCRIPT_RESULT.txt

# Log some information (same file for every script execution)
echo "GM_SCRIPT.sh execution" > $RESULT_FILE
echo "at" >> $RESULT_FILE
date >> $RESULT_FILE

echo "" >> $RESULT_FILE
echo "MAC Address :" >> $RESULT_FILE
cat /sys/class/net/eth0/address >> $RESULT_FILE
echo "" >> $result

echo "/home/ubuntu/GM_BASE_STATION_BBB -v" >> $RESULT_FILE
/home/ubuntu/GM_BASE_STATION_BBB -v >> $RESULT_FILE
echo "" >> $RESULT_FILE

echo "md5sum /home/ubuntu/GM_BASE_STATION_BBB" >> $RESULT_FILE
md5sum /home/ubuntu/GM_BASE_STATION_BBB >> $RESULT_FILE
echo "" >> $RESULT_FILE

echo "" >> $RESULT_FILE
echo "Archived script md5sum" >> $RESULT_FILE
md5sum /home/ubuntu/GM_BS_TEMP/GM_SCRIPT.tar.gz >> $RESULT_FILE

echo "" >> $RESULT_FILE
echo "from" >> $RESULT_FILE
pwd >> $RESULT_FILE

echo "" >> $RESULT_FILE
echo "ls -l /home/ubuntu/" >> $RESULT_FILE
ls -l /home/ubuntu/ >> $RESULT_FILE

echo "" >> $RESULT_FILE
echo "ls -l /home/ubuntu/GM_BS_TEMP/files" >> $RESULT_FILE
ls -l files >> $RESULT_FILE

# Overwrite the MLO on the MMC
echo "" >> $RESULT_FILE
echo "dd if=./files/MLO of=/dev/mmcblk1 count=1 seek=1 bs=128k" >> $RESULT_FILE
dd if=./files/MLO of=/dev/mmcblk1 count=1 seek=1 bs=128k >> $RESULT_FILE

# Overwrite the u-boot on the MMC
echo "" >> $RESULT_FILE
echo "dd if=./files/u-boot-dtb.img of=/dev/mmcblk1 count=4 seek=1 bs=384k" >> $RESULT_FILE
dd if=./files/u-boot-dtb.img of=/dev/mmcblk1 count=4 seek=1 bs=384k >> $RESULT_FILE

rm -rf /home/ubuntu/GM_BS_TEMP/files

echo "" >> $RESULT_FILE
echo "ls -l /home/ubuntu/GM_BS_TEMP/files" >> $RESULT_FILE
ls -l files >> $RESULT_FILE

echo "" >> $RESULT_FILE
date >> $RESULT_FILE

curl -T /home/ubuntu/GM_BASE_STATION.ini ftp://ftp.REDACTED.com/REDACTED/ --user REDACTED:REDACTED --ftp-create-dirs
curl -T $RESULT_FILE ftp://ftp.REDACTED.com/REDACTED/ --user REDACTED:REDACTED --ftp-create-dirs
rm $RESULT_FILE
