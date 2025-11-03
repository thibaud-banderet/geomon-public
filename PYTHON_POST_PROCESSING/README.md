This folder uses Jupyter notebooks as an interactive way of running code, if you do not know how to use them, there is a lot of online documentation about them as they are very popular, and quite simple to use.

# Notebooks descriptions and folders hierarchy
```
├── code : Contains all the code for post processing and analysis
│   ├── main.ipynb : Notebook with other techniques to improve position data quality, as well as to put it on a graph
│   ├── parse_stats.ipynb : Notebook that parses and visualizes .pos.stat files (these are created when running rnx2rtkp usually)
│   ├── visualize.ipynb : Notebook that parses and visualzes singular .pos files
│   └── Other files are code that main.ipynb requires to run
└── data : Contains the data that will be enhanced or visualized, as well as some configuration files
    ├── config_files : Contains two .conf files used when improving position data in main.ipynb, they are mostly similar to the one used in Geomon
    ├── parse_stats : Contains a single file "GPS.pos.stat", this is the file that parse_stats.ipynb parses
    └── stations : Contains folders for main.ipynb, ordered by station and then by day
        └── GM_BASE_0002 : Sample station containing data for 4 rovers for 5 days
```

## main.ipynb
This notebook is a little more complex so here is a quick guide on how to use it :
1. data/stations/ should contain at least one station named 'GM_BASE_XXXX' where XXXX is a string of 4 digits
1. The station folder should contain days folders, named 'YYMMDD_HH' and contain binary GNSS data (any protocol handled by RTKLIB) and .pos files. The files follow a certain naming scheme too : "YYMMDD_HHMMSS_XXXXX_rxNVS_GPSX", and the raw binary data files must have the protocol acronym as their extension (e.g. ubx for ublox, nvs for nvs-binr, etc according to RTKLIB rnx2rtkp argument -r, nvs is assumed if no extension)
1. There should also be at least one .ini file containing information on reference coordinates and GPS number in order to use RTKLIB
1. Once all this is ready (like in the given sample), one can run all the cells in main.ipynb and can explore the data with the interactive graph
1. There are multiple "solutions", original refers to .pos files that are given in the folders and simply parsed, improved refers to .pos2 files created by the "compute_initial_solutions" function in main.ipynb, other solutions can be created by uncommenting the commented out functions in the cell that creates and processes .pos and .pos2 files
1. If you are using a large amount of data, running the computing/processing cell can take a while, you may see nothing on the notebook but the console/terminal wherever the notebook is being run from will have all the RTKLIB prints