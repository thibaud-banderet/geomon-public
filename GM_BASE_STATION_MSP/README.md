# Known potential issues
- The time the MSP takes from GNSS data may be wrong (though very unlikely), it refreshes the time every hour with new GNSS data to add consistency.

# Setting up a dev environment for the BASE (any platform IAR supports)
1.  Download any commit on the git you want to start from
1.  Install the IAR framework (you will need a private key in the form of a usb stick, the stick must be connected whenever using IAR)
1.  In IAR, do File->Open->Workspace.. and select the .eww file in GM_BASE_STATION_MSP
1.  If you want to "push" your code to a BASE, connect the BASE with your PC using a debug interface and press the "Download and Debug" button on IAR
1.  You can now either run in debug mode (Note : Debug mode is quite slow and might have different behaviour because of this) or exit debug mode and reset the BASE to have it run normally !
1.  If you want to get the binary file of the program, build and the file is GM_ROVER/Debug/Exe/GM_BASE_STATION.txt

# LEDs signals the base can produce
- On a reset : All LEDs turn on, then back off.
- Start of session : Green and yellow LEDs turn on then off. More precisely, the green LED turns on whenever a message is being sent, the yellow LED turns on whenever a message is waiting on another message to be sent via radio before being sent itself.
- During session when receiving rover frames : Yellow LED turns on then off (very short time each message).
- In the event of a TRAP when using DEV environment (debug signal) : Green LED turns on -> Yellow LED turns on each bit and red LED turns on/off to indicate the bit value, this happens for 8 bits in a row -> Green LED turns off, red LED turns on then off -> Repeat back from the start. This cycles infinitely and displays 3 values, an error code, followed by 2 relevant values if any, or 0 twice. 
- When RF_CHANNEL = F and GPS_ID = 0 : Yellow LED turns on and stays on. This is to indicate that the MSP will stay in this state until reset.
- During tests (RF_CHANNEL = F and GPS_ID = some value corresponding to a test) : Green LED turns on when all is going as expected, red LED or debug signal (or reset in PROD environment) turns on when an error happens.

# Differences between DEV and PROD
⚠️ THIS REPOSITORY USES PROD ENVIRONMENT MAINLY, DO DOUBLE-CHECK STILL ⚠️
1. Make sure the `TRAP` define in BASE and ROVER is correctly set depending on what you are planning to do with this image, a DEV image most likely wants the serialDbg to analyze errors, while a PROD image would prefer the reset to be able to keep going without any intervention.
1. Watchdog timers on both BASE and ROVER might also be deactivated in a DEV scenario, but for PROD it is much better to have them activated to avoid hangs.
