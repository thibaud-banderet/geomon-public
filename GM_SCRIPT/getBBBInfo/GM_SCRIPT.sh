#!/bin/bash

# Laurent Folladore

result=/home/debian/GM_SCRIPT_RESULT.txt

cd /home/debian/

# Create result file
date > $result
echo "" >> $result

echo "MAC Address :" >> $result
cat /sys/class/net/usb2/address >> $result
echo "" >> $result

echo "gm_base_station_bbb -v" >> $result
./gm_base_station_bbb -v >> $result
echo "" >> $result

echo "md5sum gm_base_station_bbb" >> $result
md5sum gm_base_station_bbb >> $result
echo "" >> $result

# Upload ini file
curl -T /home/debian/gm_base_station_bbb/GM_BASE_STATION.ini ftp://ftp.REDACTED.com/REDACTED/ --user REDACTED:REDACTED --ftp-create-dirs

# Upload files *screenlog*
for f in *screenlog*; do
  if [ -f  "$f" ]
  then
    echo "Uploads $f"
    curl -T "$f" ftp://ftp.REDACTED.com/REDACTED/ --user REDACTED:REDACTED --ftp-create-dirs
  fi
done

# Gather system informations in a text file to upload
declare -a arr=(
"/home/debian/"
"/home/debian/gm_temp/calcstat/"
"/home/debian/gm_temp/convbin/"
"/home/debian/gm_temp/files/"
"/home/debian/gm_temp/received/"
"/home/debian/gm_temp/rnx2rtkp/"
"/home/debian/gm_temp/rnx2rtkp/ref/"
"/home/debian/gm_temp/store_ftp/"
"/home/debian/gm_temp/store_sd_card/")

for i in "${arr[@]}"; do
  echo "ls -l $i" >> $result
  ls -l "$i"      >> $result
  echo "" >> $result
done

echo "" >> $RESULT_FILE
date >> $result
curl -T $result ftp://ftp.REDACTED.com/REDACTED/ --user REDACTED:REDACTED --ftp-create-dirs
rm $result

