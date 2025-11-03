import os
import numpy as np
import re
from scipy import optimize
from coordinates import *
from read_write import *


def compute_folder_absolute(base, folder_path):
    # Initializing lists to store observation file for base and rover observation files
    list_of_base_obs_files = []
    list_of_rover_obs_files = []
    
    # Iterating through each file in the provided folder path
    for filename in os.listdir(folder_path):
        full_path = os.path.join(folder_path, filename)
        # Get the file basename and extension
        basename, extension = os.path.splitext(filename)
        if (not extension or extension in ['.nvs', '.ubx']) and "NVS_GPS" in basename:
            # check if its a base file
            if "NVS_GPS" + base.name in basename:
                # Convert the binary file to Rinex format and generate the navigation file
                convert_binary_to_Rinex(full_path)
                list_of_base_obs_files.append(full_path)
            # else its a rover file
            else:
                # Convert the binary file to Rinex format
                convert_binary_to_Rinex(full_path)
                list_of_rover_obs_files.append(full_path)
    
    # Iterating through each rover observation file
    for rover_obs in list_of_rover_obs_files:
        # Iterating through each base observation file
        for base_obs in list_of_base_obs_files:
            # if the observation files correspond, compute the position with RTKLib and exit
            if os.path.basename(base_obs).split("NVS_GPS")[0] in os.path.basename(rover_obs):
                compute_absolute_position(base_obs, rover_obs, base.refPosition, ext=".pos2")
                break

def compute_folder_relative(station,folder_path):
    # Initializing lists to store observation file for base and rover observation files
    list_of_base_obs_files = []
    list_of_rover_obs_files = []
    
    # Iterating through each file in the provided folder path
    for filename in os.listdir(folder_path):
        full_path = os.path.join(folder_path, filename)
        # Get the file basename and extension
        basename, extension = os.path.splitext(filename)
        if (not extension or extension in ['.nvs', '.ubx']) and "NVS_GPS" in basename:
            # check if its a base file
            if "NVS_GPS" + station.base.name in basename:
                # do nothing
                list_of_base_obs_files.append(full_path)
            # else it its a rover file
            else:
                # Convert the binary file to Rinex format and generate the navigation file
                convert_binary_to_Rinex(full_path)
                list_of_rover_obs_files.append(full_path)

    # Checking if there are more than one rover observation files
    if len(list_of_rover_obs_files)>1:
        # Compute every available rovers combinations (i,j) such that 1<i<j<n
        for i in range(0,len(list_of_rover_obs_files)):
            match = re.search(r'GPS(\d+)', os.path.basename(list_of_rover_obs_files[i]))
            module1 = match.group(1)
            for j in range(i+1,len(list_of_rover_obs_files)):
                match = re.search(r'GPS(\d+)', os.path.basename(list_of_rover_obs_files[j]))
                module2 = match.group(1)
                if os.path.basename(list_of_rover_obs_files[i]).split("NVS_GPS")[0] in os.path.basename(list_of_rover_obs_files[j]) and module1 != module2:
                    compute_absolute_position(list_of_rover_obs_files[i], list_of_rover_obs_files[j], station.get_rover(module1).refPosition, ext="_REF" + module1 + ".pos4")

def average_solutions(data):
    # filter data with position ratios higher than a certain threshold
    filtered_data = [row for row in data if row['ratio'] >= 8]
    
    pos_array = np.array([[row['x'],row['y'],row['z']] for row in filtered_data])
    
    if len(pos_array)>=8:
        # Calculate Q1, Q3, and IQR for each column
        Q1 = np.percentile(pos_array, 25, axis=0)
        Q3 = np.percentile(pos_array, 75, axis=0)
        IQR = Q3 - Q1
        
        # Define bounds
        lower_bound = Q1 - 1.5 * IQR
        upper_bound = Q3 + 1.5 * IQR

        # Remove outliers
        new_array = pos_array[np.all((pos_array >= lower_bound) & (pos_array <= upper_bound), axis=1)]
        
        # add conditions on the number of points left and the IQR range
        if len(new_array) >= 5 and np.all(IQR<=0.03):
            return np.median(pos_array,axis=0), 5
        else:
            return None,0
    else:
        return None,0

def combine_positions(pos_list):
    highest_ratio = 0
    highest_ratio_positions = []   
    # Find the highest ratio and collect all positions with that ratio
    for pos, ratio in pos_list:
        if pos is not None:
            if ratio > highest_ratio:
                highest_ratio = ratio
                highest_ratio_positions = [pos]
            elif ratio == highest_ratio:
                highest_ratio_positions.append(pos)
    # If there are positions with the highest ratio, take their average
    if highest_ratio_positions:
        return  np.mean(np.array(highest_ratio_positions),axis=0), highest_ratio
    # If ratio is None for all positions, take the average of all positions
    else:
        return None,0

def extract_solutions(extension,module,folder_path):
    # main function to parse the pos files generated by RTKPost
    # and output a solution as a single position
    
    solution = {}
    pos_list = []
    
    # gather all the solutions of certain extension in a folder
    for filename in os.listdir(folder_path):
        full_path = os.path.join(folder_path, filename)
        if filename.endswith("NVS_GPS" + module + extension):
            metadata, data = parse_pos_file(full_path)
            if data != []:
                pos_list.append(average_solutions(data))
                
    if pos_list == []:
        solution = None
    else:
        # combine positions if there are multiple pos files
        position,ratio = combine_positions(pos_list)
        if position is None:
            solution = None
        else:
            if metadata["coordinates"] == "lat/lon/height":
                llh = position
                xyz = conv_llh_to_ECEF(llh)
            elif metadata["coordinates"] == "x/y/z-ecef":
                xyz = position
                llh = conv_ECEF_to_llh(xyz)
            solution  = {
                        "ratio": ratio,
                        "lat/lon/height": llh,
                        "x/y/z-ecef": xyz,
                        "norm": 1.0, 
                        }
    return solution

def extract_missing_base_solutions(dir,folder,pbar=None):
    # main function to parse baseline solutions for network computation
    solutions = {}
    folder_path = os.path.join(dir, folder)
    for filename in os.listdir(folder_path):
        # Get the file basename and extension
        basename, extension = os.path.splitext(filename)
        if extension == ".pos4":
            match = re.search(r'(\d+)_REF(\d+)', basename)
            full_name = match.group(0)
            rover = match.group(1)
            ref = match.group(2)
            #compute the solution out of the pos4 files
            solution = extract_solutions(".pos4",full_name,folder_path)
            if solution is not None:
                #store the solutions of baselines as tuple (rover,ref)
                solutions[(rover,ref)] = solution
        
    if pbar is not None:    
        pbar.update(1)
    
    return solutions

def average_edge_solutions(solutions,lst,ref,dir):
    # computes the average over many positions on the left or right edges
    idx = lst.index(ref)
    nb_points = 30
    if dir == "left":
        if idx-nb_points>0:
            sub_list = lst[idx-nb_points:idx+1]
        else:
            sub_list = lst[0:idx+1]
    elif dir == "right":
        sub_list = lst[idx:idx+nb_points+1]
    
    vec = np.zeros((len(sub_list),3))
    for i,date in enumerate(sub_list):
        vec[i] = solutions[date]["x/y/z-ecef"]
    
    # computes and return the average of the positions on the edge
    return np.mean(vec,axis=0)

      
def solve_baselines(solutions,rover_ref_dict):
    # Initialize an empty set to store the unique rover identifiers
    rover_set = set([])
    
    # Iterate through the keys of the solutions dictionary.
    # If a rover identifier has no left/right edge references, remove it from the solutions.
    # Else, add the rover identifier to rover_set.
    for tuple in solutions.keys():
        for rover in tuple:
            if rover not in list(rover_ref_dict.keys()):
                del solutions[tuple]
            else:
                rover_set = rover_set.union(rover)
    
    # do not continue if network of rovers is less than 3
    if len(rover_set)<3:
        return None
    
    # Convert the unique rover identifiers to a numpy array.
    rovers=np.array(list(rover_set))
    
    # Initialize two matrices to store left and right reference points for rovers.
    left = np.zeros((len(rovers),3))
    right = np.zeros((len(rovers),3))
    
    # Populate the left and right matrices with reference points from rover_ref_dict.
    for i in range(len(rovers)):
        left[i] = rover_ref_dict[rovers[i]][0]
        right[i] = rover_ref_dict[rovers[i]][1]
    
    # Initialize bound vectors and constraints for optimization, all t should be in the range [0,1]
    lb = np.zeros(len(rovers))
    ub = np.ones(len(rovers))
    keep_feasible = np.ones(len(rovers))
    bounds = optimize.Bounds(lb, ub, keep_feasible=keep_feasible)

    # Initialize matrices to store the solution baseline and matrix coefficients.
    b = np.zeros((len(solutions),3))
    A = np.zeros((len(solutions),len(rovers)))
    
    # Populate b with baseline-ecef from solutions and A with coefficients.
    for j,(rover,ref) in enumerate(solutions.keys()):
        b[j] = solutions[(rover,ref)]["baseline-ecef"]
        for i in range(len(rovers)):
            if rovers[i] == rover:
                A[j][i] = 1
            elif rovers[i] == ref:
                A[j][i] = -1
    
    # Reshape b and expand A using the Kronecker product
    b = b.reshape(-1)
    A = np.kron(A,np.eye(3))
    
    # x is parametrized on a line, all t in the range [0,1], x is between left and right reference points
    def x_line(t):
        return left + (right-left)*t.reshape((-1, 1))
    
    # objective function for the line optimization
    def f_line(t):
        x = x_line(t).reshape(-1)
        e = A@x-b
        return e.T@e
    
    # Perform the line optimization and extract the optimal parameters t.
    # x_init = left
    result = optimize.minimize(f_line,lb,jac='3-point',bounds=bounds)
    t = result["x"]
    # computes x0 as a function of the solutions coefficients t
    x0 = x_line(t)
    
    # store the line solution
    solutions_line = {}
    for i in range(len(rovers)):
        solution  = {
                    "ratio": 8,
                    "lat/lon/height": conv_ECEF_to_llh(x0[i]),
                    "x/y/z-ecef": x0[i],
                    "norm": 0.0, 
                    }
        
        solutions_line[rovers[i]] = solution


    
    # this part generates 2 orthogonal vectors a2,a3 to the line vector a1
    # it uses the Gram-Schmidt process
    a1 = right-left
    a1 = a1/np.linalg.norm(a1,axis=1,keepdims=True)
    d = np.tile(np.array([0,0,1]),(len(a1),1))
    for i in range(len(d)):
        while np.dot(a1[i],d[i])>0.9:
            d[i] = np.random.rand(3)
            d[i] = d[i]/np.linalg.norm(d[i])

    a2 = d - np.sum(a1 * d, axis=1).reshape((-1,1))*a1
    a2 = a2/np.linalg.norm(a2,axis=1,keepdims=True)
    a3 = np.cross(a1,a2,axis=1)
    
    # x is parametrized on a plane perpendicular to the line, using the orthogonal vectors a2,a3
    def x_plane(s,t):
        return x0 + a2*s.reshape((-1, 1)) + a3*t.reshape((-1, 1))
    
    # objective function for the plane optimization with regularization term
    def f_plane(param):
        s,t = param[:len(rovers)],param[len(rovers):]
        x = x_plane(s,t).reshape(-1)
        e = A@x-b
        diff = x-x0.reshape(-1)
        return e.T@e + 0.1*diff.T@diff
    
    # Perform the plane optimization and extract the optimal parameters s,t.
    # x_init = x0 (computed previously on the line)
    result = optimize.minimize(f_plane,np.zeros(len(rovers)*2),method='BFGS',jac='3-point')
    #x = result["x"].reshape(-1,3)
    out = np.array(result["x"])
    s,t = out[:len(rovers)],out[len(rovers):]
    # computes x as a function of the solutions coefficients s,t
    x = x_plane(s,t)
    
    # store the plane solution
    solutions_plane = {}
    for i in range(len(rovers)):
        solution  = {
                    "ratio": 8,
                    "lat/lon/height": conv_ECEF_to_llh(x[i]),
                    "x/y/z-ecef": x[i],
                    "norm": 0.0, 
                    }
        
        solutions_plane[rovers[i]] = solution
    
    
    
    # objective function for the ball optimization with regularization term
    def f_ball(x):
        e = A@x-b
        diff = x-x0.reshape(-1)
        return e.T@e + 0.1*diff.T@diff
    
    # Perform the ball optimization and extract the optimal solutions x.
    # x_init = x0 (computed previously on the line)
    result = optimize.minimize(f_ball,x0.reshape(-1),method='BFGS',jac='3-point')
    x = result["x"].reshape(-1,3)
    
    # store the ball solution
    solutions_ball = {}
    for i in range(len(rovers)):
        solution  = {
                    "ratio": 8,
                    "lat/lon/height": conv_ECEF_to_llh(x[i]),
                    "x/y/z-ecef": x[i],
                    "norm": 0.0, 
                    }
        
        solutions_ball[rovers[i]] = solution
    
    # return all solutions
    return {"line base":solutions_line,"plane base":solutions_plane,"ball base":solutions_ball}

