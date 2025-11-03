# BBB Image Builder
This folder contains scripts to create and write images to an SD card, it is taken from https://github.com/RobertCNelson/omap-image-builder by Robert C. Nelson, who is part of the BeagleBoard team. This folder also has a few additions to the setup_sdcard.sh script to make Geomon-specific modifications and have the SD card image directly ready.

# Installing the Geomon Virtual Machine
In order to simplify the image creation, there is a virtual image setup specifically for it. Download the file at https://www.dropbox.com/scl/fi/2wk57wux24fum5nsz3wdj/GeomonVM.ova?rlkey=rtj3lhkeb3s0ezv975t4t8dyb&e=1&dl=0, install VirtualBox and select File->Import a virtual appliance, select the downloaded .ova file and press Finish. This VM comes with everything required already installed and should be able to go through the image creation without any errors. The password is temppwd.

# Creating your own Linux image for the BBB
This requires a Debian OS (or maybe the OS you want to build, or any Linux OS except for WSL). They also take quite a while and a lot of memory, so running them on the BeagleBone directly is not recommended.
1. Open a terminal and run `su` to login as root, the password is temppwd if you are using the Geomon image.
1. Run `git clone https://gitlab.com/infrasurvey/geomon.git` to copy the files to the Debian OS. You will need your gitlab login with access to the Geomon gitlab.
1. If you want to directly put the flash image on an SD card plugged in your computer, make sure that the SD card is visible from your Linux OS. Some useful links on how to do that are given below.
1. Make sure you are in `geomon/BBB_IMAGE_BUILD/`, the following commands need to be ran from this folder.
1. Open `build_geomon_image.sh` and make sure that your SD card is the same device as the one used in the script (/dev/sdb by default).
1. Run `./build_geomon_image.sh`, depending on how the Linux OS is setup, this is prone to errors coming from many different places, there is a list of encountered issues along with their solution below.
1. The image file is under `deploy/geomon/geomon-2gb.img`. 
1. If you are using the Geomon image, check under Devices->Shared folders to modify where the shared folder is located in Windows. If not, you can set a shared folder yourself, just make sure the Guest additions are installed.
1. If you are using the Geomon image, you can run `mv /deploy/geomon/geomon-2gb.img /media/sf_VM_SHARED` to move the image in the shared folder. You can then retrieve it and use it however you like. There are a lot of tools to flash .img files to an SD card, Win32DiskImager is recommended for Windows.

## Encountered issues and solutions
A script does not have execute permissions (Permission error) : chmod +x path/to/script.sh 
sbin is not in $PATH (command not found, happened with fsck) : https://stackoverflow.com/questions/14637979/how-to-permanently-set-path-on-linux-unix

## Useful links
- https://forum.beagleboard.org/t/creating-a-custom-bbb-debian-image-non-interactively/31368/2 : Information on the original git this folder is based on.
- https://www.virtualbox.org/manual/ch09.html#adv-storage-config : Information on how to make an SD card visible on a Linux VirtualBox VM
- https://superuser.com/questions/1760579/accessing-physical-disk-from-virtualbox-access-denied : More information/troubleshooting related to the SD card.
- https://forums.virtualbox.org/viewtopic.php?t=106267 : More information/troubleshooting related to the SD card.
- https://elinux.org/BeagleBoardDebian#Debian_.28buster.29 : Information on the setup_sdcard.sh script.

## Extra information
The main files that can be modified in this folder are :
- `configs/geomon.conf` : This contains the packages to install to the image as well as some other information.
- `RootStock-NG.sh` : This is the main image building script, it is barely changed currently but is likely to get a few changes
- `tools/setup_sdcard.sh` : This is the "post-build" preparation of the image, it contains all the modifications Geomon requires in the image.

/boot/uEnv.txt tells the kernel to use overlayroot=tmpfs, this means that upon reboot, the original filesystem will be read-only to avoid corruption and unexpected changes. On top of it, a temporary filesystem (which gets emptied every reboot) serves for temporary changes. This works well for all of Geomon except when we want to change configuration/script files (e.g. the .ini). When we do, we remount the original filesystem as read-write, write to it and remount it again as read-only, this is also reflected in GM_SCRIPTs that want to make permanent changes to files. The location of the original filesystem is /media/root-ro and the "overlay" read-write temporary filesytem is located at /media/root-rw. Note that it is also possible to run `overlayroot-chroot` to explore the read-only filesystem as a normal single filesystem, and `exit` to exit back to the overlay.