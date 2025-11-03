#!/bin/bash

# Laurent Folladore

# This script "GM_SCRIPT.sh" is a GEOMON GM_BASE_STATION
# It has to be archived in "GM_SCRIPT.tar.gz" and put in a GEOMON FTP directory
# Downloaded by GM_BASE_STATION in its "/home/debian/gm_temp"
# there, it is uncompressed and executed within a maximum execution time of 30s

RESULT_FILE=/home/debian/GM_SCRIPT_RESULT.txt

# Log some information (same file for every script execution)
echo "GM_SCRIPT.sh execution" > $RESULT_FILE
echo "at" >> $RESULT_FILE
date >> $RESULT_FILE

echo "" >> $RESULT_FILE
echo "MAC Address :" >> $RESULT_FILE
cat /sys/class/net/usb2/address >> $RESULT_FILE

echo "" >> $RESULT_FILE
echo "/home/debian/gm_base_station_bbb -v" >> $RESULT_FILE
/home/debian/gm_base_station_bbb -v >> $RESULT_FILE

echo "" >> $RESULT_FILE
echo "md5sum /home/debian/gm_base_station_bbb" >> $RESULT_FILE
md5sum /home/debian/gm_base_station_bbb >> $RESULT_FILE

echo "" >> $RESULT_FILE
echo "Archived script md5sum" >> $RESULT_FILE
md5sum /home/debian/gm_temp/GM_SCRIPT.tar.gz >> $RESULT_FILE

echo "" >> $RESULT_FILE
echo "from" >> $RESULT_FILE
pwd >> $RESULT_FILE

echo "" >> $RESULT_FILE
echo "ls -l /home/debian/" >> $RESULT_FILE
ls -l /home/debian/ >> $RESULT_FILE

echo "" >> $RESULT_FILE
echo "ls -l /home/debian/gm_temp/files" >> $RESULT_FILE
ls -l /home/debian/gm_temp/files >> $RESULT_FILE

# Make the filesystem read-write to replace files
mount -o remount,rw /media/root-ro /media/root-ro

# Replace the convbin executable "/home/debian/bin/convbin"
if [ -f "/home/debian/gm_temp/files/convbin" ]; then
  echo "" >> $RESULT_FILE
  echo "old convbin file is replaced" >> $RESULT_FILE
  md5sum /media/root-ro/home/debian/bin/convbin >> $RESULT_FILE
  mv -f /home/debian/gm_temp/files/convbin /media/root-ro/home/debian/bin/convbin
  echo "by current convbin file" >> $RESULT_FILE
  md5sum /media/root-ro/home/debian/bin/convbin >> $RESULT_FILE
fi

# Replace the rnx2rtkp executable "/home/debian/bin/rnx2rtkp"
if [ -f "/home/debian/gm_temp/files/rnx2rtkp" ]; then
  echo "" >> $RESULT_FILE
  echo "old rnx2rtkp file is replaced" >> $RESULT_FILE
  md5sum /media/root-ro/home/debian/bin/rnx2rtkp >> $RESULT_FILE
  mv -f /home/debian/gm_temp/files/rnx2rtkp /media/root-ro/home/debian/bin/rnx2rtkp
  echo "by current rnx2rtkp file" >> $RESULT_FILE
  md5sum /media/root-ro/home/debian/bin/rnx2rtkp >> $RESULT_FILE
fi

# Replace the leapseconds file "/home/debian/leapseconds.txt"
if [ -f "/home/debian/gm_temp/files/leapseconds.txt" ]; then
  echo "" >> $RESULT_FILE
  echo "old leapseconds.txt file is replaced" >> $RESULT_FILE
  mv -f /home/debian/gm_temp/files/leapseconds.txt /media/root-ro/home/debian/leapseconds.txt
  echo "by current leapseconds.txt file" >> $RESULT_FILE
fi

# Replace the rnx2rtkp config file "/home/debian/rtkpost/rtkpost_0.conf"
if [ -f "/home/debian/gm_temp/files/rtkpost_0.conf" ]; then
  echo "" >> $RESULT_FILE
  echo "old rtkpost_0.conf file is replaced" >> $RESULT_FILE
  mv -f /home/debian/gm_temp/files/rtkpost_0.conf /media/root-ro/home/debian/rtkpost/rtkpost_0.conf
  echo "by current rtkpost_0.conf file" >> $RESULT_FILE
fi

# Replace the rnx2rtkp config file for UBX only "/home/debian/rtkpost/rtkpost_0_ubx.conf"
if [ -f "/home/debian/gm_temp/files/rtkpost_0_ubx.conf" ]; then
  echo "" >> $RESULT_FILE
  echo "old rtkpost_0_ubx.conf file is replaced" >> $RESULT_FILE
  mv -f /home/debian/gm_temp/files/rtkpost_0_ubx.conf /media/root-ro/home/debian/rtkpost/rtkpost_0_ubx.conf
  echo "by current rtkpost_0_ubx.conf file" >> $RESULT_FILE
fi

# Make the filesystem read-only again
mount -o remount,ro /media/root-ro /media/root-ro

echo "" >> $RESULT_FILE
date >> $RESULT_FILE

curl -T /home/debian/GM_BASE_STATION.ini ftp://ftp.REDACTED.com/REDACTED/ --user REDACTED:REDACTED --ftp-create-dirs
curl -T $RESULT_FILE ftp://ftp.REDACTED.com/REDACTED/ --user REDACTED:REDACTED --ftp-create-dirs
rm $RESULT_FILE
