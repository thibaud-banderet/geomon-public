#! /bin/bash

if [ -f "/home/debian/gm_temp/gm_base_station_bbb" ]; then
  echo New executable found, backing up current one and replacing it
  
  mount -o remount,rw /media/root-ro /media/root-ro

  mv /media/root-ro/home/debian/gm_base_station_bbb /media/root-ro/home/debian/gm_base_station_bbb_OLD

  mv /media/root-ro/home/debian/gm_temp/gm_base_station_bbb /media/root-ro/home/debian/gm_base_station_bbb

  chmod +x /media/root-ro/home/debian/gm_base_station_bbb
  chmod +x /home/debian/gm_base_station_bbb

  mount -o remount,ro /media/root-ro /media/root-ro

  echo Replacement done !
fi

echo Starting gm_base_station_bbb binary
cd /home/debian
exec screen -d -m -S geomon -L /home/debian/gm_base_station_bbb
