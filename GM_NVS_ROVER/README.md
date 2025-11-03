# Setting up a dev environment for the ROVER (any platform IAR supports)
1.  Download any commit on the git you want to start from
1.  Install the IAR framework (you will need a private key in the form of a usb stick, the stick must be connected whenever using IAR)
1.  In IAR, do File->Open->Workspace.. and select the .eww file in GM_ROVER
1.  If you want to "push" your code to a ROVER, connect the ROVER with your PC using a debug interface and press the "Download and Debug" button on IAR
1.  You can now either run in debug mode (Note : Debug mode is quite slow and might have different behaviour because of this) or exit debug mode and reset the ROVER to have it run normally !
1.  If you want to get the binary file of the program, build and the file is GM_ROVER/Debug/Exe/GM_GPS.txt

# LEDs signals the rover can produce
- On a reset : All LEDs turn on, then back off.
- During a session : Green and yellow LEDs turn on and off every now and then. More precisely, the green LED turns on whenever a message is being sent, the yellow LED turns on whenever a message is waiting on another message to be sent via radio before being sent itself.
- In the event of a TRAP when using DEV environment (debug signal) : Green LED turns on -> Yellow LED turns on each bit and red LED turns on/off to indicate the bit value, this happens for 8 bits in a row -> Green LED turns off, red LED turns on then off -> Repeat back from the start. This cycles infinitely and displays an error code.
- During tests (RF_CHANNEL = F and GPS_ID = some value corresponding to a test) : Green LED turns on when all is going as expected, red LED or debug signal (or reset in PROD environment) turns on when an error happens.

# Differences between DEV and PROD
⚠️ THIS REPOSITORY USES PROD ENVIRONMENT MAINLY, DO DOUBLE-CHECK STILL ⚠️
1. Make sure the `TRAP` define in BASE and ROVER is correctly set depending on what you are planning to do with this image, a DEV image most likely wants the serialDbg to analyze errors, while a PROD image would prefer the reset to be able to keep going without any intervention.
1. Watchdog timers on both BASE and ROVER might also be deactivated in a DEV scenario, but for PROD it is much better to have them activated to avoid hangs.
