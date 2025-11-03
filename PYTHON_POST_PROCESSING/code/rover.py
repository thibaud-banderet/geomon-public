import os
from datetime import datetime
from processing import *
import numpy as np
from tqdm.notebook import tqdm
from concurrent.futures import ThreadPoolExecutor, as_completed
import copy


class Rover:
    def __init__(self, name, dir, refPosition = None):
        self.name = name
        self.dir = dir
        self.refPosition = refPosition
        self.valid_folders = {}
        self.all_solutions = {}
        self.solutions = {}
        
    def add_folder(self, folder):
        # add a folder to existing list of folders
        date = datetime.strptime(folder, "%y%m%d_%H")
        self.valid_folders[date] = folder
        self.solutions[date] = None
    
    def set_reference(self):
        # set the reference position for the local ENU reference frame
        for solution in self.solutions.values():
            if solution is not None and solution["ratio"]>=5:
                self.refPosition = [solution["lat/lon/height"],solution["x/y/z-ecef"]]
                break
    
    def process_original_solutions(self):
        # process and store the original solutions 
        for date,folder in tqdm(self.valid_folders.items(), desc=f"Compute original solutions, Rover {self.name}", unit="day"):
            self.solutions[date] = extract_solutions(".pos",self.name,os.path.join(self.dir,folder))
            if self.solutions[date] is not None:
                # set the norm to 0 to restricting looping many times over the solution with refine_initial_solutions() since the raw data
                # may not be available anymore
                self.solutions[date]["norm"] = 0.0
        
        # set the position of reference of the rover for the ENU local coordinates transformation
        self.set_reference() 
        compute_enu_solutions(self.refPosition,self.solutions)
        # store the solutions in the corresponding type
        self.all_solutions["original"] = copy.deepcopy(self.solutions)
 
    def process_initial_solutions(self):
        for date,folder in tqdm(self.valid_folders.items(), desc=f"Compute initial solutions, Rover {self.name}", unit="day"):
            solution = extract_solutions(".pos2",self.name,os.path.join(self.dir,folder))
            if solution is not None:
                self.solutions[date] = solution
         
        self.set_reference()        
        compute_enu_solutions(self.refPosition,self.solutions) 
        self.all_solutions["improved"] = copy.deepcopy(self.solutions)
    
    def recompute_position(self, base, key, position):
        folder_path = os.path.join(self.dir, self.valid_folders[key])
        # initialize the list of Rinex observation files of the folder
        list_of_base_obs_files = []
        list_of_rover_obs_files = []
        for filename in os.listdir(folder_path):
            # Get the file basename and extension
            basename, extension = os.path.splitext(filename)
            if extension == ".obs":
                if "NVS_GPS" + base.name in basename:
                    list_of_base_obs_files.append(os.path.join(folder_path,basename))
                elif "NVS_GPS" + self.name in basename:
                    list_of_rover_obs_files.append(os.path.join(folder_path,basename))

        # computes the solution for each rover from each Rinex file associated with the correct reference Rinex file
        for rover_obs in list_of_rover_obs_files:
            export_position_to_Rinex(rover_obs,position)
            for base_obs in list_of_base_obs_files:
                if os.path.basename(base_obs).split("NVS_GPS")[0] in os.path.basename(rover_obs):
                    compute_absolute_position(base_obs, rover_obs, base.refPosition,ext=".pos3")
                    break
                
    def _refine_solution(self,base,key,start_pos,pbar):
        #set the maximum number of iteration
        max_iter = 3
        for i in range(max_iter): 
            self.recompute_position(base,key,start_pos)
            self.solutions[key] = extract_solutions(".pos3",self.name,os.path.join(self.dir,self.valid_folders[key]))
            if self.solutions[key] is None:
                #print("Fixed solutions did not converge for rover",self.name,"on day",self.valid_folders[key])
                break
            new_pos = self.solutions[key]["x/y/z-ecef"]
            # if the latest solution is very close to the previous one, it has converged and we exit the loop 
            self.solutions[key]["norm"] = np.linalg.norm(new_pos-start_pos)
            if self.solutions[key]["norm"]<=0.01:
                break
        # if the position has been iterating a "max_iter" number of times it has not converged so output None
        if i+1 == max_iter:
            self.solutions[key] = None
            
        pbar.update(1)
        
        # return if the algorithm has been able to compute a solution or not
        return self.solutions[key] is not None
                
    def refine_initial_solutions(self, base):
        # refine the ".pos3" solutions by iterating over themselves many times
        keys = list(self.solutions.keys())

        with tqdm(total=len(keys), desc=f"Refine initial solutions, Rover {self.name}", unit="day") as pbar:
            with ThreadPoolExecutor() as executor:
                futures = {executor.submit(self._refine_solution,base,key,self.solutions[key]["x/y/z-ecef"],pbar): key for key in keys if self.solutions[key] is not None}
                for future in as_completed(futures):
                    try:
                        future.result()
                    except Exception as e:
                        print(f"An exception occurred: {e}")
        
        # computes the solutions in the ENU reference frame
        compute_enu_solutions(self.refPosition,self.solutions)
        self.all_solutions["refined"] = copy.deepcopy(self.solutions)
    
    def find_fillable_gaps(self,base):
        #initialize the gaps list
        gaps = {}
        # get the list of days with Rinex observation files for the base and rover respectively
        base_bin_dir_keys = list(get_valid_obs_directories(base.name,base.dir,base.valid_folders).keys())
        rover_bin_dir_keys = list(get_valid_obs_directories(self.name,self.dir,self.valid_folders).keys())
        
        # loop over every day and their corresponding solutions
        for date,solution in self.solutions.items():
            # add the day to the gaps list if the solution does not already exist but the Rinex observation files exist
            if solution is None and date in base_bin_dir_keys and date in rover_bin_dir_keys:
                gaps[date] = False
        
        return gaps
    
    def find_missing_base_dates(self,base):
         # get the list of days with Rinex observation files for the base and rover respectively
        base_bin_dir_keys = list(get_valid_obs_directories(base.name,base.dir,base.valid_folders).keys())
        rover_bin_dir_keys = list(get_valid_obs_directories(self.name,self.dir,self.valid_folders).keys())
        
        # return the list of days with valid Rinex files for the rover but no Rinex file for the base
        return [date for date in rover_bin_dir_keys if date not in base_bin_dir_keys]
    
    def get_closest_edge(self,valid_list,missing_list):
        edge = {}
        for valid_date in valid_list:
            # computes the nearest neighbour of the valid list from the missing list
            closest_date = min(missing_list, key=lambda missing_date: abs(missing_date - valid_date))
            edge.setdefault(closest_date, []).append(valid_date)
        
        # returns the closest reference day for each previously computed nearest missing day value
        return {missing_date: min(ref_list, key=lambda ref: abs(missing_date-ref)) for missing_date,ref_list in edge.items()}
    
    def get_left_right_edges(self,valid_list,missing_list):
        # returns the nearest neighbour valid day from the left and from the right for each day in the missing list
        dates_with_edges = {}
        for missing_date in missing_list:
            if missing_date > valid_list[0] and missing_date < valid_list[-1]:
                for i in range(1, len(valid_list)):
                    if valid_list[i] > missing_date:
                        dates_with_edges[missing_date] = (valid_list[i-1],valid_list[i])
                        break
        return dates_with_edges
               
    def fill_gaps(self,base):
        #initialize the success counter of filled gaps to 0
        success = 0
        
        # find all dates with invalid solutions that could potentially be found
        gaps = self.find_fillable_gaps(base)
        
        if len(gaps) == 0:
            print(f"No gaps found for Rover {self.name}")
            self.all_solutions["neighbours"] = copy.deepcopy(self.solutions)
            return

        # loop over the days
        with tqdm(total=len(gaps), desc=f"Filling gaps, Rover {self.name}", unit="day") as pbar:
            # loop until all days have been processed
            while any(not gaps[date] for date in gaps):
                
                # define the valid and the missing list
                valid_list = [date for date,solution in self.solutions.items() if solution is not None]
                missing_list = [date for date,filled in gaps.items() if not filled]
                
                # get the list of days in the missing list with their nearest neighbour reference 
                edge = self.get_closest_edge(valid_list,missing_list)
                                 
                with ThreadPoolExecutor() as executor:
                    # process the maximum number of days with independant reference in parallel
                    futures = {executor.submit(self._refine_solution,base,key,self.solutions[ref]["x/y/z-ecef"],pbar): ref for key,ref in edge.items()}
                    for future in as_completed(futures):
                        try:
                            success += future.result()  # get the result or exception
                        except Exception as e:
                            print(f"An exception occurred: {e}")
                
                for day in edge.keys():
                    gaps[day]=True
                
            compute_enu_solutions(self.refPosition,{day: self.solutions[day] for day in gaps.keys()})
        print(f"Success of filling gaps for Rover {self.name}: {success}/{len(gaps)}")
        self.all_solutions["neighbours"] = copy.deepcopy(self.solutions)
    