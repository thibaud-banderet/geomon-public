from tqdm.notebook import tqdm
import os
from datetime import datetime
import re  # for regular expressions
from collections import OrderedDict
from joblib import Parallel, delayed
from concurrent.futures import ThreadPoolExecutor, as_completed
from rover import Rover
from processing import *
from read_write import *
import copy


class Station:
    def __init__(self,dir):
        self.dir = dir
        self.name = os.path.basename(dir.rstrip("\\")).split('BASE_')[1]
        self.folders = self.get_folders()
        base_params,starting_day = self.get_base_params()
        self.valid_folders = self.get_valid_folders(starting_day)
        self.base,self.rovers = self.set_base_and_rovers(base_params) 
    
    def get_rover(self,module):
        # returns the corresponding rover object
        for rover in self.rovers:
            if rover.name == module:
                return rover
                
    def get_valid_folders(self,starting_day):
        # returns the list of folders since the last time the reference has changed
        valid_folders = {}
        for folder in self.folders:
            try:
                folder_date = datetime.strptime(folder, '%y%m%d_%H')
                if folder_date > starting_day:
                    valid_folders[folder_date]=folder
            except ValueError:
                # Skip the directory if the date format is incorrect
                continue
        return valid_folders
    
    def get_folders(self):
        # returns the folders of measurements inside the station directory
        folders = []
        for item in os.listdir(self.dir):
            full_path = os.path.join(self.dir, item)
            if os.path.isdir(full_path):
                if item.startswith("00"):
                    # rename the folder with the correct date since the "00" is due to the reset of the internal clock of the base station
                    # and the date has been wrongly set to 00.00.2000
                    item = rename_directory(self.dir,item)
                folders.append(item)
        return folders
        
    def get_base_params(self):
        # extracts the reference parameters from the ".ini" files
        extracted_dicts = []
        modified_ini_days = []

        for file in os.listdir(self.dir):
            if file.endswith(".ini"):
                extracted_values = read_ini_file(os.path.join(self.dir,file))
                if len(extracted_values)>0:
                    #print(f"Found all the information in: {file}")
                    #print("Extracted values:", extracted_values)
                    extracted_dicts.append(extracted_values)
                    basename = os.path.basename(file)
                    date_obj = datetime.strptime(basename[:9], '%y%m%d_%H')
                    modified_ini_days.append(date_obj)
        
        if len(extracted_dicts) > 1:
            for i in reversed(range(len(extracted_dicts)-1)):
                if extracted_dicts[i] != extracted_dicts[i+1]:
                    print("Base parameters have changed!")
                    return extracted_dicts[i+1],modified_ini_days[i+1]
                if i == 0:
                    return extracted_dicts[0],modified_ini_days[0]
        elif len(extracted_dicts) > 0:
            return extracted_dicts[0],modified_ini_days[0]
        else:
            print("Base parameters are missing")
            return {},0
                 
    def set_base_and_rovers(self, base_params):
        #initialize the base and rovers objects with their respective folders
        base_module = base_params["GPS_MODULE"]
        llh = np.array([float(base_params["LATITUDE"]),float(base_params["LONGITUDE"]),float(base_params["ALTITUDE"])])
        refPosition = [llh,conv_llh_to_ECEF(llh)]
        base = Rover(base_module,self.dir,refPosition)
        
        rover_list = {}
        for folder in self.valid_folders.values():
            dir_path = os.path.join(self.dir,folder)
            for filename in os.listdir(dir_path):
                # Get the file basename
                basename, _ = os.path.splitext(filename)
                # Check if file has "NVS_GPS" in its basename
                if "NVS_GPS" in basename:
                    match = re.search(r'GPS(\d+)', basename)
                    module = match.group(1)
                    
                    if module == base_module:
                        base.add_folder(folder)
                    else:
                        if module not in rover_list.keys():
                            rover_list[module] = Rover(module,self.dir)
                        rover_list[module].add_folder(folder)
        
        # Sort the rover_list dictionary by its keys (converted to integers)
        sorted_rover_list = OrderedDict(sorted(rover_list.items(), key=lambda x: int(x[0])))
        
        return base, list(sorted_rover_list.values())
    
    def compute_initial_solutions(self):
        # computes the solutions with an improved configuration compared to the original solutions. Generates ".pos2" solution files
        folders = tqdm(self.valid_folders.values(), desc="Processing days", unit="dir")
        Parallel(n_jobs=-1, verbose=0, backend='loky', prefer='threads')(delayed(compute_folder_absolute)(self.base,os.path.join(self.dir,day_folder)) for day_folder in folders)
    
    def process_original_solutions(self):
        # process the solutions from the original ".pos" files generated by the base station
        with ThreadPoolExecutor() as executor:
            futures = {executor.submit(rover.process_original_solutions): rover for rover in self.rovers}
            for future in as_completed(futures):
                try:
                    future.result()  # get the result or exception
                except Exception as e:
                    print(f"An exception occurred: {e}")
    
    def process_initial_solutions(self):
        # process the ".pos2" solution files with the improved configuration
        with ThreadPoolExecutor() as executor:
            futures = {executor.submit(rover.process_initial_solutions): rover for rover in self.rovers}
            for future in as_completed(futures):
                try:
                    future.result()  # get the result or exception
                except Exception as e:
                    print(f"An exception occurred: {e}")
        
    def refine_initial_solutions(self,module=None):
        # Refine the positions on themselves by initializing the Kalman filter with the last computed solution and iterating multiple times. Generates ".pos3" files.
        if module is None:
            with ThreadPoolExecutor() as executor:
                futures = {executor.submit(rover.refine_initial_solutions,self.base): rover for rover in self.rovers}
                for future in as_completed(futures):
                    try:
                        future.result()  # get the result or exception
                    except Exception as e:
                        print(f"An exception occurred: {e}")
        else:
            rover = self.get_rover(module)
            rover.refine_solutions(self.base)
    
    def fill_gaps(self):
        # Compute additional solutions by initializing the Kalman filter with the positions from nearest neighbours. Generates ".pos3" files
        with ThreadPoolExecutor() as executor:
            futures = {executor.submit(rover.fill_gaps,self.base): rover for rover in self.rovers}
            for future in as_completed(futures):
                try:
                    future.result()  # get the result or exception
                except Exception as e:
                    print(f"An exception occurred: {e}")
    
    def find_all_missing_base_dates(self):
        # initialize an empty set of dates and a dictionary of references
        date_set = set([])
        reference_dict = {}
        
        for rover in self.rovers:
            # set the list of days with a valid solution
            valid_list = sorted([date for date,solution in rover.solutions.items() if solution is not None])
            
            # set the list of days without reference data
            missing_list = rover.find_missing_base_dates(self.base)
            
            # For every missing reference day, store its closest valid solution from the left and from the right
            missing_dates_with_edges = rover.get_left_right_edges(valid_list,missing_list)
            
            # Add the missing dates to the missing list of other rovers
            date_set = date_set.union(set(list(missing_dates_with_edges.keys())))
            for date,refs in missing_dates_with_edges.items():
                # computes the average positions of the left and right closest valid solutions 
                left_solution = average_edge_solutions(rover.solutions,valid_list,refs[0],dir="left")
                right_solution = average_edge_solutions(rover.solutions,valid_list,refs[1],dir="right")
                
                # add the average left and right position references to the corresponding date and rover
                reference_dict.setdefault(date, {}).update({rover.name : (left_solution,right_solution)})
                        
        return sorted(date_set),reference_dict
        
    def compute_missing_base_positions(self):
        # Computes all baseline combinations of the rovers network for each day. Generates ".pos4" files
        if len(self.find_all_missing_base_dates()[0]):
            folders = tqdm([self.valid_folders[date] for date in self.find_all_missing_base_dates()[0]],desc="Processing days", unit="dir")
            Parallel(n_jobs=-1, verbose=0, backend='loky', prefer='threads')(delayed(compute_folder_relative)(self,os.path.join(self.dir,day_folder)) for day_folder in folders)
        
    def process_missing_base_positions(self):        
        
        # set the list of day with missing reference and there references dictionary
        date_set,rovers_ref_dict = self.find_all_missing_base_dates()
        
        
        solutions_all_days = {}

        # If no missing base dates, just ignore
        if len(date_set) == 0:
            return
        
        ## process all combinations of solutions from the available rovers network
        with tqdm(total=len(date_set), desc=f"Extract missing base solutions", unit="day") as pbar:
            with ThreadPoolExecutor() as executor:
                futures = {executor.submit(extract_missing_base_solutions,self.dir,self.valid_folders[date],pbar): date for date in date_set}
                for future in as_completed(futures):
                    date = futures[future]
                    try:
                        solutions_all_days[date] = future.result() # get the result or exception
                    except Exception as e:
                        print(f"An exception occurred: {e}")
        
        ## compute the baselines from the ".pos4" files solutions
        for solutions in solutions_all_days.values():
            for (rover,ref),solution in solutions.items():
                solution = compute_baseline(self.get_rover(ref).refPosition[1],solution)
        
        
        # Initialize the baseline solutions with the latest solutions
        for rover in self.rovers:
             rover.all_solutions["line base"] = copy.deepcopy(rover.solutions)
             rover.all_solutions["plane base"] = copy.deepcopy(rover.solutions)
             rover.all_solutions["ball base"] = copy.deepcopy(rover.solutions)
        
        # Loop over the missing reference days    
        for day in tqdm(date_set, desc=f"Filling missing base gaps", unit="day"):
            # require the number of available baselines to be at least 2, implies at least 3 rovers
            if len(solutions_all_days[day])>=2:
                # compute the positions of the rovers by solving the least square problems
                multiple_solutions = solve_baselines(solutions_all_days[day],rovers_ref_dict[day])
                
                # store the resulting solutions in the corresponding arrays
                if multiple_solutions is not None:
                    for key,solutions in multiple_solutions.items():
                        for rover_name,solution in solutions.items():
                            rover = self.get_rover(rover_name)
                            rover.all_solutions[key][day] = solution
                            
                    for rover_name,solution in list(multiple_solutions.values())[-1].items():
                        rover = self.get_rover(rover_name)
                        rover.solutions[day] = solution
        
        # compute the ENU solutions and store them in the corresponding arrays            
        for rover in self.rovers:
            compute_enu_solutions(rover.refPosition,rover.solutions)
            for solutions in rover.all_solutions.values():
                compute_enu_solutions(rover.refPosition,solutions)
                
                            
    def export_solutions(self,dir):
        # export the solutions in the dir sub-folder of the station 
        
        # loop over the rovers
        for rover in self.rovers:
            # loop over the different types of solutions
            for sol_type, solutions in rover.all_solutions.items():
                dest_dir = os.path.join(self.dir,dir,sol_type)
                # Create destination directory if it doesn't exist
                if not os.path.exists(dest_dir):
                    os.makedirs(dest_dir)
                filename = os.path.join(dest_dir,f"solutions_Rover_{rover.name}.csv")
                #save the solutions to csv file
                save_solutions_to_csv(filename,solutions)
                
    def load_solutions(self,dir):
        # load the solutions from the dir sub-folder of the station
        
        # loop over the rovers
        for rover in self.rovers:
            rover.all_solutions = {}
            src_dir = os.path.join(self.dir,dir)
            # loop over the types of solutions
            for item in os.listdir(src_dir):
                src_item_path = os.path.join(src_dir, item)
                if os.path.isdir(src_item_path):
                    for sub_item in os.listdir(src_item_path):
                        if re.search(r'Rover_(\d+)',sub_item).group(1) == rover.name:
                            filename = os.path.join(src_item_path,sub_item)
                            rover.all_solutions[item.rstrip("\\")] = load_solutions_from_csv(filename)
                            break            
            