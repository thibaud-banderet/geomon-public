# Known potential issues
- The SD card grows as it saves all files that get sent to FTP, make sure there is enough storage or that it is emptied regularly enough (it grows very slowly)
- When transferring files to the BBB using scp, line endings are kept the same as on the source, so make sure that files have LF endings before copying them on the BBB. This can be done by setting autocrlf to input on git. rsync can also be used instead of scp to allow changing line endings.
- If the BBB does not have internet access for a long time, the STOREFTP folder keeps growing and might take all the space left, leading to issues.
- Screenlogs do not include the logs from the BBB waking up before the session, if these are important just upload them before it shuts down

# Setting up a dev environment for the isolated BBB (Windows)
1.  Download a clean Debian image from the BeagleBoard website (you can find images in the forum like https://forum.beagleboard.org/t/debian-12-x-bookworm-monthly-snapshot-2023-10-07/36175 or at https://www.beagleboard.org/distros, though the second one does not contain all of them), or create your own with the above guide, or even use any BBB image you may already have.
1.  Write this image to a MicroSD card (done using Win32DiskImager), the card needs about 4GB of space.
1.  Put the MicroSD card in the BBB and plug it to your laptop/PC using the MicroUSB-USB cable.
1.  You can now connect to the BBB via ssh at 192.168.7.2. The user:password combination is debian:temppwd (VSCode's Remote-SSH extension was used but any ssh tool works).
1.  Now that you are connected you can upload/download/read/edit/run files on the BBB through your PC and work on the project !

Note : To upload files you will most likely need to change the folder permissions on the BBB first, if you do, please change the permissions back to what they were before.

# Creating a working image from the git files
⚠️ This is still (most likely) functional, but it is recommended to use the BBB_IMAGE_BUILD folder instead, as it is kept up to date and more automated ⚠️

This repo folder contains all the files that were added or modified in the original Debian image. Every file is contained in the same folders as it is on the image (i.e. the path is the same on the git as it is in the image). The following steps mentions all the files as well as other steps required for creating the working image. Files can be added to the image either through drag and drop (you will need to change folder permissions for it to work as explained above, this can also only be done with VSCode) or by running nano /path/to/file and writing the contents of the file directly (this does not work for binaries like devmem2 !), you can also use a Windows terminal and run scp (e.g. scp -r geomon\GM_BASE_STATION_BBB\home\debian debian@192.168.7.2:/home/).
#### Adding all the files
1. `sudo -i` : most of the following commands require sudo so login as root for the whole session.
1. `/etc/systemd/system/gm_base_station_bbb.service` : this file represents a systemd service and is responsible for starting the gm_base_station_bbb binary file.
1. `systemctl enable gm_base_station_bbb.service` : this command makes the service start every boot.
1. `/etc/udev/rules.d/40-huawei.rules` : this file runs a script that allows the 4G usb dongle (BROVI E3372-325) to be recognized correctly and to function.
1. `/home/debian/*` : this is the core of Geomon's BBB module, it contains the following :
    - bin : contains the binaries needed from RTKLIB to process positions (RTKLIB_2.4.2_p13)
    - rtkpost : contains the config files for rnx2rtkp to run
    - GM_SCRIPT : contains scripts to upload certain information to the FTP server
    - libraries : contains the Curl library, eventually it should probably be moved to a more typical folder like /usr/local/bin
    - src : contains the source code of Geomon's BBB module.
    - GM_BASE_STATION.ini : template initialization file for gm_base_station_bbb
    - leapseconds.txt : information used by gm_base_station_bbb
    - Makefile : makefile of Geomon's BBB module, contains make clean, make all and make dir (dir does not need to be used by the user directly)
    - run.sh : script ran by the gm_base_station_bbb service, prepares and starts the gm_base_station_bbb binary
1. `chmod 755 /home/debian/run.sh` : this command makes the file executable.
1. `chmod 755 /home/debian/bin/convbin` and `chmod 755 /home/debian/bin/rnx2rtkp` : these commands make the files executable.
1. `/usr/local/bin/brovi_switch` : this is the script that 40-huawei.rules runs.
1. `/usr/local/bin/devmem2` : this file is a binary that is required by gm_base_station_bbb (and brovi_switch).
1. `chmod 755 /usr/local/bin/devmem2` and `chmod 755 /usr/local/bin/brovi_switch` : these commands make the files executable.
1. `/usr/sbin/init-beagle-flasher` : this file is modified to create the directories Geomon requires on the MMC when flashing.
1. `chmod 755 /usr/sbin/init-beagle-flasher` : this command makes the file executable.
#### ⚠️ THE FOLLOWING COMMANDS REQUIRE THE BBB TO BE CONNECTED TO THE INTERNET, PLUG AN ETHERNET CABLE TO IT BEFORE RUNNING THEM ⚠️
1. `apt-get update` : this needs to be ran for the next command to not fail, if you just created the image it is not needed.
1. `apt-get install network-manager` : this package handles the internet connection via the 4G usb dongle automatically.
1. `apt-get install screen` : this package is used for gm_base_station_bbb to run in the background while still being able to access the process' console at any time.
1. `apt-get install overlayroot` : this lets us use an overlay filesystem (more in [Notes](#notes))
1. `apt-get upgrade` : this upgrades all packages, it tends to make things run faster and smoother but it might introduce small errors that need to be fixed. If you just created the image it is not needed.
#### Final commands
1. `cd /home/debian` -> `make clean` -> `make all` : this creates the executable gm_base_station_bbb.
1. `/etc/systemd/journald.conf` : if you want to limit how much space journalctl uses, uncomment SystemMaxUse and write the limit you want (e.g. 100M for 100MB), default is 10% of the disk space.
1. `reboot` : rebooting to make sure everything is up to date before preparing to flash.
1. `sudo -i` : login as root again.
1. `rm -dr /var/cache/` : this folder will not regrow when the BBB is used purely for Geomon.
1. Make sure the current `/boot/uEnv.txt` has the same version as the one here, if not the BBB will not work.
1. `/boot/uEnv.txt` : this file enables UART1 for communicating with the MSP microcontroller and sets the OS to use an overlay filesystem, more on this in [Notes](#notes). This is only done now so rebooting earlier does not use an overlay filesystem yet.
#### If you want to flash the MMC
1. `enable-beagle-flasher` : Note that if the MMC only has 2GB storage (old ones do), you will most likely not have space to use remote-ssh from vscode and you will have to free some space after flashing (ncdu -x can help a lot, but usually it will be /var/cache/). You can also use something different like Putty, which does not require any space. If you end not using vscode but used it earlier, make sure to run rm -dr /home/debian/.vscode-server/
#### Notes
If you save this image as a .img file using Win32DiskImager, the file will be the size of the SD card even if in reality it is under 2GB (if not, make sure to remove unused files to be). You can change this by running truncate --size=$[4196352*512] my_image.img in a linux terminal (e.g. WSL for Windows). Make sure the truncated image works as it may have gotten corrupted (just try using it on the BBB and make sure everything is working). The size used here is the same size as the original image file for Geomon which is used in production. Since some revisions used in Geomon have only 2GB memory in the MMC, flashing a 4GB image fails.

/boot/uEnv.txt tells the kernel to use overlayroot=tmpfs, this means that upon reboot, the original filesystem will be read-only to avoid corruption and unexpected changes. On top of it, a temporary filesystem (which gets emptied every reboot) serves for temporary changes. This works well for all of Geomon except when we want to change configuration/script files (e.g. the .ini). When we do, we remount the original filesystem as read-write, write to it and remount it again as read-only, this is also reflected in GM_SCRIPTs that want to make permanent changes to files. The location of the original filesystem is /media/root-ro and the "overlay" read-write temporary filesytem is located at /media/root-rw. Note that it is also possible to run `overlayroot-chroot` to explore the read-only filesystem as a normal single filesystem, and `exit` to exit back to the overlay.