# GEOMON : Low-cost GNSS System For Monitoring Landslide Displacements
## Folder Structure
```
├── BBB_IMAGE_BUILD : Contains all files used to build the BBB Linux image from scratch
├── CONFIG_FILES : Contains all modifiable text-based config files in the BBB
│   ├── GM_BASE_STATION.ini : The default .ini file for the Geomon project with a definition for each parameter
│   ├── leapseconds.txt : The default leap seconds file for RTKLIB, contains information on leap seconds (https://en.wikipedia.org/wiki/Leap_second)
│   ├── rtkpost_0.conf : The default config file for RTKLIB, namely contains used frequencies and constellations
│   └── rtkpost_0_ubx.conf : The config file for RTKLIB when both the reference and the rover are UBX, namely contains used frequencies and constellations
├── FLOW_DIAGRAMS : Contains 3 flow diagrams of Geomon, 1 for each "part" of the project (BBB, BASE MSP and ROVER) with basic flow and timings
├── GM_BASE_STATION_BBB : Contains all files used in the BeagleBone Black (BBB), paths correspond to the paths inside of the BBB
├── GM_BASE_STATION_MSP : Contains all files used in the Base station's MSP430 Microcontroller
├── GM_NVS_ROVER : Contains all files used in the NVS Rover's MSP430 Microcontroller, this is the old version of the Rover
├── GM_SCRIPT : Contains scripts that can be run by the BBB
├── GM_UBX_ROVER : Contains all files used in the UBX Rover's MSP430 Microcontroller, this is the new version of the Rover
├── PYTHON_POST_PROCESSING : Contains all the files related to a python/juypter notebook project allowing for data enhancement and analysis
└── RTKLIB : Contains all modified/used files from RTKLIB in the BBB
```
Most folders have another README with detailed information about their content and related things.

A report in French is also available here (geomon_2_rapport.pdf), along with data sheets that are unavailable on the internet related to the project (YLYNX_RM1 files).