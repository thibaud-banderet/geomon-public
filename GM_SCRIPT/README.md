# Scripts for Geomon BBB
The Geomon BBB is able to retrieve scripts from the FTP server and run them, allowing for extra customization and improvised changes or logging.

Two "template" scripts are provided, but any script works as long as it can be used the same way.

- getBBBInfo gathers information about the BBB and its contents, and uploads the results in a file on the FTP (/data/Geomon/uploaded/)
- replaceRtklib is used to replace convbin and rnx2rtkp (the two RTKLIB binaries), leapseconds, rtkpost_0_ubx.conf and rtkpost_0.conf (3 RTKLIB config files) 

A third script, changeBootPriority, can only be used on older BBB versions (<2.00) and allows to update the BBB's image without holding the BOOT button when turning it on, as it is hard to reach.

Please keep the tar.gz files up to date with their respective scripts and files, and please double-check the scripts and files within them before using them.
## How to compile
### Generate GM_SCRIPT.tar.gz
Make sure your script and the files you want to replace are in the following structure :
```
├── GM_SCRIPT.sh : The script that will be run
└── files : The folder containing any files the script uses (any file you want to replace for replaceRTKLIB)
    ├── convbin : If you want to replace RTKLIB's convbin binary
    ├── rnx2rtkp : If you want to replace RTKLIB's rnx2rtkp binary
    ├── leapseconds.txt : If you want to replace RTKLIB's leapseconds file
    ├── rtkpost_0_ubx.conf : If you want to replace RTKLIB's configuration file for UBX only
    └── rtkpost_0.conf : If you want to replace RTKLIB's default configuration file
```
Files that do not need to be changed do not need to be put in, if the script uses no files, the files folder can be removed.

On Windows 11, select both GM_SCRIPT.sh and files, right-click and select "Compress to (Compresser vers)"->"Additional options (Options supplémentaires)", make sure the options are the same as the image below and then press "create".

![Archive format: tar (GNU), Compression method: Gzip](compress_options.png?raw=true "Compressing options")

Rename your compressed file to "GM_SCRIPT", the extension needs to be ".tar.gz" but it is not displayed correctly by Windows and is already correct.

### Send the script to be executed
Put your compressed file on the FTP server, inside of your base's folder ("GM_BASE_XXXX"), make sure the full name is "GM_SCRIPT.tar.gz" (Filezilla displays it correctly).

The script will be renamed with a time prefix once it has been downloaded by the BBB.