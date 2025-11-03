import math
import numpy as np

def conv_llh_to_ECEF(array):
    #conversion of coordinates from latitude, longitude, height to x, y, z in ECEF reference frame
    
    lat, lon, h = array
    # WGS-84 ellipsiod parameters
    a = 6378137.0  # semi-major axis in meters
    f = 1 / 298.257223563  # flattening
    e2 = 2 * f - f ** 2  # square of eccentricity
    
    # Convert latitude and longitude from degrees to radians
    lat = math.radians(lat)
    lon = math.radians(lon)
    
    # Prime vertical radius of curvature
    N = a / math.sqrt(1 - e2 * math.sin(lat) ** 2)
    
    # Calculate ECEF coordinates
    X = (N + h) * math.cos(lat) * math.cos(lon)
    Y = (N + h) * math.cos(lat) * math.sin(lon)
    Z = ((1 - e2) * N + h) * math.sin(lat)
    
    return np.array([X, Y, Z])

def conv_ECEF_to_llh(array):
    #conversion of coordinates from x, y, z in ECEF to latitude, longitude, height reference frame
    
    X, Y, Z = array
    # WGS-84 ellipsoid parameters
    a = 6378137.0  # semi-major axis in meters
    f = 1 / 298.257223563  # flattening
    e2 = 2 * f - f ** 2  # square of eccentricity
    
    # Calculate longitude
    lon = math.atan2(Y, X)
    
    # Initializations for latitude
    p = math.sqrt(X ** 2 + Y ** 2)
    old_lat = math.atan2(Z, p * (1 - e2))
    new_lat = 0
    
    # Iterate to approximate latitude
    while True:
        N = a / math.sqrt(1 - e2 * math.sin(old_lat) ** 2)
        h = p / math.cos(old_lat) - N
        new_lat = math.atan2(Z, p * (1 - e2 * N / (N + h)))
        
        if abs(new_lat - old_lat) < 1e-12:
            break
        
        old_lat = new_lat
    
    # Convert latitude and longitude to degrees
    lat = math.degrees(new_lat)
    lon = math.degrees(lon)
    return np.array([lat, lon, h])

def compute_enu_solutions(refPosition,solutions):
    #computes the ENU transformation of coordinates with respect to a reference position
    
    llh_ref, ecef_ref = refPosition
    lat_ref,lon_ref,_ = llh_ref
    
    # Convert latitude and longitude from degrees to radians
    lat_ref = np.radians(lat_ref)
    lon_ref = np.radians(lon_ref)
    
    # Calculate the rotation matrix
    R = np.array([[-np.sin(lon_ref), np.cos(lon_ref), 0],
                [-np.sin(lat_ref)*np.cos(lon_ref), -np.sin(lat_ref)*np.sin(lon_ref), np.cos(lat_ref)],
                [np.cos(lat_ref)*np.cos(lon_ref), np.cos(lat_ref)*np.sin(lon_ref), np.sin(lat_ref)]])
    
    # Compute and store the ENU tranformation
    for key in solutions.keys():
        if solutions[key] is not None:
            ecef = solutions[key]["x/y/z-ecef"]
            solutions[key]["ENU"] = np.dot(R,ecef-ecef_ref)
            
def compute_baseline(refPosition,solution):
    # Computes and returns the baseline vector from a point to its reference
    if solution is not None:
        solution["baseline-ecef"] = solution["x/y/z-ecef"]-refPosition
    return solution