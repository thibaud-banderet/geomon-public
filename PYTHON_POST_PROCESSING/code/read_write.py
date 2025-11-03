import os
import subprocess
from datetime import datetime
import csv
import numpy as np


convbin_path = r"..\code\RTKLIB\convbin.exe"
rnx2rtkp_path = r"..\code\RTKLIB\rnx2rtkp.exe"
RTKPost_Static = r"..\data\config_files\RTKLIB_STATIC_combined_llh.conf"
RTKPost_Fixed =  r"..\data\config_files\RTKLIB_FIXED_combined_llh.conf"
RTKPost_Static_ubx = r"..\data\config_files\RTKLIB_STATIC_combined_llh_ubx.conf"
RTKPost_Fixed_ubx =  r"..\data\config_files\RTKLIB_FIXED_combined_llh_ubx.conf"

def read_ini_file(file_path):
    # Defining the list of keywords that will be searched within the file
    keys_to_find = [
        "[GPS_REFERENCE]",
        "GPS_MODULE",
        "LATITUDE",
        "LONGITUDE",
        "ALTITUDE"
    ]
    
    # Using a set to keep track of which keys have been found (sets automatically avoid duplicate entries)
    found_keys = set()
    
    # Dictionary to store extracted key-value pairs from the file
    extracted_values = {}
    
    # Open and read the file line-by-line
    with open(file_path, 'r') as file:
        for line in file:
            # Stripping the line to remove leading/trailing whitespaces and newline characters
            line = line.strip()
            
            # Looping through each keyword to check if it is present at the start of the line
            for key in keys_to_find:
                if line.startswith(key):
                    # If the keyword is found, add it to the found_keys set
                    found_keys.add(key)
                    
                    # Check if the line contains an equal sign, indicating a key-value pair
                    if "=" in line:
                        # Split the line into key and value based on "=" and store in the dictionary
                        key_part, value_part = line.split("=", 1)
                        extracted_values[key_part.strip()] = value_part.strip()
                        
                        # If a semicolon exists in the value part, it indicates a comment.
                        # Split based on ";" and store only the value, ignoring the comment
                        if ";" in value_part:
                            value, comment = value_part.split(";", 1)
                            extracted_values[key_part.strip()] = value.strip()
                        
    # Check if all the keywords were found in the file by comparing sets
    if found_keys == set(keys_to_find):
        # If all keys are found, return the extracted values
        return extracted_values
    else:
        # If any key is missing, return an empty dictionary
        return {}

def rename_directory(dir, folder):
    # Constructing the full path to the target folder
    full_path = os.path.join(dir, folder)
    
    # Iterating through each item in the specified directory
    for sub_item in os.listdir(full_path):
        # Check if the sub-item ends with '.pos' (i.e., is a .pos file)
        if sub_item.endswith('.pos'):
            # Opening and reading the .pos file
            with open(os.path.join(full_path, sub_item), 'r') as f:
                lines = f.readlines()  # Reading all lines of the file
                
                # Iterating through each line in the .pos file
                for line in lines:
                    # Extracting observation start time
                    if "obs start" in line:
                        # Extracting, formatting, and converting the obs start string to a datetime object
                        obs_start_str = line.split(":", 1)[1].strip().split(" ")[0:2]
                        obs_start_str = " ".join(obs_start_str)
                        obs_start = datetime.strptime(obs_start_str, "%Y/%m/%d %H:%M:%S.%f")
                    
                    # Extracting observation end time
                    if "obs end" in line:
                        # Extracting, formatting, and converting the obs end string to a datetime object
                        obs_end_str = line.split(":", 1)[1].strip().split(" ")[0:2]
                        obs_end_str = " ".join(obs_end_str)
                        obs_end = datetime.strptime(obs_end_str, "%Y/%m/%d %H:%M:%S.%f")
            
            # Comparing the dates of the observation start and end times
            if obs_start.date() == obs_end.date():
                # Forming a new folder name using the observation end time
                basename = obs_end.strftime("%y%m%d_%H")
                
                # Renaming the folder using the newly formed name and returning the new name
                os.rename(full_path, os.path.join(dir, basename))
                return basename
    
    # Returning the original folder name if no renaming was performed
    return folder


def parse_pos_file(filename):
    metadata = {}
    data = []
    
    with open(filename, 'r') as f:
        for line in f:
            line = line.strip()
            if line.startswith('%'):
                # Parse metadata line
                key_value = line[1:].split(':')
                if len(key_value) == 2:
                    key, value = key_value
                    metadata[key.strip()] = value.strip()
                elif "WGS84" in line:
                    if "x/y/z-ecef" in line:
                        metadata["coordinates"] = "x/y/z-ecef"
                    elif "lat/lon/height" in line:
                        metadata["coordinates"] = "lat/lon/height"
                    else:
                        metadata["coordinates"] = None
            else:
                # Parse data line
                fields = line.split()
                if len(fields) >= 15:
                    row = {
                        "date_time": fields[0] + " " + fields[1],
                        "x": float(fields[2]),
                        "y": float(fields[3]),
                        "z": float(fields[4]),
                        "Q": int(fields[5]),
                        "ns": int(fields[6]),
                        "sdx": float(fields[7]),
                        "sdy": float(fields[8]),
                        "sdz": float(fields[9]),
                        "sdxy": float(fields[10]),
                        "sdyz": float(fields[11]),
                        "sdzx": float(fields[12]),
                        "age": float(fields[13]),
                        "ratio": float(fields[14])
                    }
                    data.append(row)
    
    return metadata, data

def get_valid_obs_directories(name,dir,valid_folders):
    folders = {}
    for date,folder in valid_folders.items():
        dir_path = os.path.join(dir,folder)
        for filename in os.listdir(dir_path):
            if filename.endswith("NVS_GPS" + name + ".obs"):
                folders[date]=folder
                break
    return folders

def convert_binary_to_Rinex(filename):
    # Function wrapper to launch RTKLib convbin for the conversion from raw data to Rinex observation file
    filename_no_extension,  extension = os.path.splitext(filename)
    if extension:
        extension = extension[1:]
    else:
        extension = "nvs"
    convbin_cmd = ' '.join([convbin_path, filename, "-r", extension, "-v", "3.02", "-q '' -l '' -s ''", "-n", f"{filename_no_extension}{extension}.n", "-od -os -oi -ot -ol", "-o", f"{filename_no_extension}.obs"])
    subprocess.run(convbin_cmd)
    
def export_position_to_Rinex(file_path,position):
    #Function to specify the starting position in the Rinex observation file
    
    x,y,z = [coord for coord in position]
    
    with open(file_path + ".obs", 'r') as infile:
        lines = infile.readlines()

    with open(file_path + ".obs", 'w') as outfile:
        for line in lines:
            if 'APPROX POSITION XYZ' in line:
                # Replace the XYZ values in the line
                # Assuming that the values are formatted in fixed-width columns
                updated_line = f"{x:14.4f}{y:14.4f}{z:14.4f}                  APPROX POSITION XYZ\n"
                outfile.write(updated_line)
            else:
                outfile.write(line)

def compute_absolute_position(base, rover, refPosition, ext):
    base, base_ext = os.path.splitext(base)
    rover, rover_ext = os.path.splitext(rover)
    if base_ext:
        base_ext = base_ext[1:]
    if rover_ext:
        rover_ext = rover_ext[1:]
    #Function wrapper to launch RTKPost on the specified Rinex files
    if base_ext == "ubx" and rover_ext == "ubx":
        if ext == ".pos2":
            config = RTKPost_Static_ubx
        elif ext == ".pos3":
            config = RTKPost_Fixed_ubx
        elif ".pos4" in ext:
            config = RTKPost_Static_ubx
    else:
        if ext == ".pos2":
            config = RTKPost_Static
        elif ext == ".pos3":
            config = RTKPost_Fixed
        elif ".pos4" in ext:
            config = RTKPost_Static

    folder = base.rsplit("\\", maxsplit=1)[0] + "\\"
        
    rnx2rtkp_cmd = ' '.join([rnx2rtkp_path, "-k", config, "-o", f"{rover}{ext}", "-l", ' '.join(refPosition[0].astype(str).tolist()), f"{rover}.obs", f"{base}.obs", f"{folder}*{rover_ext}.n"])
    subprocess.run(rnx2rtkp_cmd)
    
def save_solutions_to_csv(filename,solutions):
    # Open the file in write mode ('w') and create a CSV writer object
    with open(filename, 'w', newline='') as csvfile:
        writer = csv.writer(csvfile)
        
        # Write header
        writer.writerow(["datetime", "latitude (deg)", "longitude (deg)", "height (m)", "x-ecef (m)", "y-ecef (m)", "z-ecef (m)", "x-enu (m)", "y-enu (m)", "z-enu (m)"])
        
        # Iterate over the data and write each row to the CSV
        for datetime,solution in solutions.items():
            if solution is not None:
                # Convert the datetime object and NumPy arrays to string representations
                writer.writerow([
                    datetime.strftime("%Y-%m-%d %H:%M:%S"),  # Format datetime as string
                    *map(str, solution["lat/lon/height"]),  # Convert array to comma-separated string
                    *map(str, solution["x/y/z-ecef"]),
                    *map(str, solution["ENU"])
                ])
                
def load_solutions_from_csv(filename):
    solutions = {}    
    with open(filename, 'r') as csvfile:
        reader = csv.reader(csvfile)
        # Skip header
        next(reader)
        # Iterate over the rows in the CSV
        for row in reader:
            # Convert data back to original data types
            solution = solutions[datetime.strptime(row[0], "%Y-%m-%d %H:%M:%S")] = {}
            solution["lat/lon/height"] = np.array([row[1],row[2],row[3]],dtype=np.float64)
            solution["x/y/z-ecef"] = np.array([row[4],row[5],row[6]],dtype=np.float64)
            solution["ENU"] = np.array([row[7],row[8],row[9]],dtype=np.float64)
    
    return solutions