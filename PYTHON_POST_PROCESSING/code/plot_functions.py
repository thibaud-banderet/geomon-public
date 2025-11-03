import plotly.graph_objects as go
from dash import Dash  # Import JupyterDash
from dash import dcc, html
from dash.dependencies import Input, Output
import numpy as np

# Define a function to plot stations
def plot_stations(stations):
    # Create a Dash application
    app = Dash(__name__)
    
    # Define the layout of the application
    app.layout = html.Div([
            
            #Dropdown menu for selecting the station
            html.Div([
                html.Label('Station:', style={'margin-right': '10px'}),
                dcc.Dropdown(
                    id='station-dropdown',
                    options=[{'label': station.name, 'value': index} for index,station in enumerate(stations)],
                    value=0,
                    style={
                        'display': 'inline-block',  # This ensures that the dropdown and the label are side by side
                        'align-self': 'center',  # Center the dropdown with respect to the label
                        'width': '60px',

                    }
                ),
            ], style={
                'position': 'absolute', 'left': '3.8%', 'top': '7%', 'z-index': '10',
                'display': 'flex',  # Use flexbox for layout
                'flex-direction': 'row',  # Layout the children (label and dropdown) in a row
                'align-items': 'center'  # Vertically center-align the children
            }),
            
            # Dropdown menu for selecting the type of plot
            html.Div([
                html.Label('Plot type:', style={'margin-right': '10px'}),
                dcc.Dropdown(
                    id='plot-type-dropdown',
                    options=[{'label': "2D-ENU", 'value': "2D"},{'label': "3D-ENU", 'value': "3D"}],
                    value="2D",
                    style={
                        'display': 'inline-block',  # This ensures that the dropdown and the label are side by side
                        'align-self': 'center',  # Center the dropdown with respect to the label
                        'width': '80px',

                    }
                ),
            ], style={
                'position': 'absolute', 'left': '2.0%', 'top': '15%', 'z-index': '9',
                'display': 'flex',  # Use flexbox for layout
                'flex-direction': 'row',  # Layout the children (label and dropdown) in a row
                'align-items': 'center'  # Vertically center-align the children
            }),
            
            # Dropdown menu for selecting the rover
            html.Div([
                html.Label('Select Rover:', style={'margin-right': '10px'}),
                dcc.Dropdown(
                    id='rover-dropdown',
                    value=0,
                    style={
                        'display': 'inline-block',  # This ensures that the dropdown and the label are side by side
                        'align-self': 'center',  # Center the dropdown with respect to the label
                        'width': '60px',

                    })
            ], style={
                'position': 'absolute', 'left': '2.4%', 'top': '23%', 'z-index': '8',
                'display': 'flex',  # Use flexbox for layout
                'flex-direction': 'row',  # Layout the children (label and dropdown) in a row
                'align-items': 'center'  # Vertically center-align the children
            }),
            
            # Dropdown menu for selecting the type of solutions
            html.Div([
                html.Label('Solutions:', style={'margin-right': '10px'}),
                dcc.Dropdown(
                    id='solutions-dropdown',
                    value="original",
                    style={
                        'display': 'inline-block',  # This ensures that the dropdown and the label are side by side
                        'align-self': 'center',  # Center the dropdown with respect to the label
                        'width': '105px',

                    })
            ], style={
                'position': 'absolute', 'left': '0.9%', 'top': '31%', 'z-index': '7',
                'display': 'flex',  # Use flexbox for layout
                'flex-direction': 'row',  # Layout the children (label and dropdown) in a row
                'align-items': 'center'  # Vertically center-align the children
            }),
            dcc.Graph(
                id='rover-plot',
                config={'responsive':True},
                style={'height': '96vh', 'width': '98vw'}),
        ])
    
    # Define callback to update rover dropdown menu based on selected station
    @app.callback(
            Output('rover-dropdown', 'options'),
            [Input('station-dropdown', 'value')]
        )
    def generate_rover_dropdown(selected_station_index):
        # Generating options for rover dropdown dynamically from the 'rovers' of selected station
        return [{'label': rover.name, 'value': index} for index,rover in enumerate(stations[selected_station_index].rovers)]
    
    # Define callback to update solution dropdown menu based on selected station and rover
    @app.callback(
            Output('solutions-dropdown', 'options'),
            [Input('station-dropdown', 'value'),
             Input('rover-dropdown', 'value'),]
        )
    def generate_solutions_dropdown(selected_station_index,rover_index):
        # Generating options for solution dropdown dynamically from the 'all_solutions' of selected rover from selected station
        return [{'label': key, 'value': key} for key in stations[selected_station_index].rovers[rover_index].all_solutions.keys()]
    
    # Define callback to update the graph based on selected values from all dropdowns
    @app.callback(
            Output('rover-plot', 'figure'),
            [Input('station-dropdown', 'value'),
             Input('rover-dropdown', 'value'),
             Input('plot-type-dropdown', 'value'),
             Input('solutions-dropdown', 'value'),]
        )
    def update_graph(station_index,rover_index,view,solution_type):
        # Retrieving solutions based on selected values
        solutions = stations[station_index].rovers[rover_index].all_solutions[solution_type]
        
        # Generating a figure based on the selected view type
        if view == "2D":
            fig = plot2D_ENU_solutions(solutions)
        elif view == "3D":
            fig = plot3D_ENU_solutions(solutions)

        return fig
    
    # Start the Dash app in the browser at the local adress http://127.0.0.1:8050/ 
    app.run_server(mode="external")
    
def plot2D_ENU_solutions(solutions):
    
    # Create a plotly figure
    fig = go.Figure()
    
    # Define the dropdown menu with options to select trace
    buttons_ENU = [
                    dict(label="All",
                        method="update",
                        args=[{"visible":[True,True,True]}]),
                    dict(label="East",
                        method="update",
                        args=[{"visible":[True,False,False]}]),
                    dict(label="North",
                        method="update",
                        args=[{"visible":[False,True,False]}]),
                    dict(label="Up",
                        method="update",
                        args=[{"visible":[False,False,True]}]),
    ]
    
    # Update layout for better visualization
    fig.update_layout(
        xaxis_title="Temps",
        yaxis_title="Déplacement",
        yaxis_ticksuffix=" cm",  # This adds the unit "cm" to y-axis values
        #height=900,  # Adjust as needed
        autosize=True,
        plot_bgcolor = "white",
        legend=dict(
                x=0.95,              # Adjust as needed
                y=0.95,                # Adjust as needed
                font=dict(size=15), # Adjust as needed
                xanchor='right',   # Can be 'left', 'center', or 'right'
                yanchor='top'       # Can be 'top', 'middle', or 'bottom'
                ),
        margin=dict(t=10, b=10, l=280, r=10),
        template="plotly_white",
        xaxis=dict(gridcolor='black'),  # Initial grid color
        yaxis=dict(gridcolor='black'),  # Initial grid color
        updatemenus=[
            
            # Define buttons for trace East, North, Up
            dict(
                type="buttons",
                showactive=True,
                buttons=list(buttons_ENU),                   
                x=-0.15,
                xanchor="right",
                y=0.3,
                yanchor="middle", 
            ),
            
            # Define background color button
            dict(buttons=list([
                dict(label="White",
                    method="relayout",
                    args=[{
                        "plot_bgcolor": "white",
                        "xaxis.gridcolor": "black",
                        "yaxis.gridcolor": "black"
                        }]),
                dict(label="Black",
                    method="relayout",
                    args=[{
                    "plot_bgcolor": "black",
                    "xaxis.gridcolor": "white",
                    "yaxis.gridcolor": "white"
                        }])
                ]),
                #pad={"l": 10, "t": 10},                    
                x=-0.15,
                xanchor="right",
                y=0.1,
                yanchor="middle",    
            ),
        ]
    )
        
    dates = []
    coordinates = []
    for date,solution in solutions.items():
        if solution is not None:
            dates.append(date)
            coordinates.append(solution["ENU"])
    
    if coordinates != []:      
        matrix = 100*np.array(coordinates)
        
        # Define marker size
        marker_size = 3  # Adjust as needed
        
        # Define custom colors for traces
        colors = ['blue', 'green', 'red']  # East, North, Up respectively
        
        # Add traces for each coordinate with adjusted marker size and custom colors
        fig.add_trace(go.Scatter(x=dates, y=matrix[:,0], mode='markers', name='East', 
                                marker=dict(size=marker_size, color=colors[0]),visible = True,
                                hovertemplate="%{x|%d-%m-%Y %H:%M}: %{y}<extra></extra>"))
        fig.add_trace(go.Scatter(x=dates, y=matrix[:,1], mode='markers', name='North', 
                                marker=dict(size=marker_size, color=colors[1]),visible = True,
                                hovertemplate="%{x|%d-%m-%Y %H:%M}: %{y}<extra></extra>"))
        fig.add_trace(go.Scatter(x=dates, y=matrix[:,2], mode='markers', name='Up', 
                                marker=dict(size=marker_size, color=colors[2]),visible = True,
                                hovertemplate="%{x|%d-%m-%Y %H:%M}: %{y}<extra></extra>"))
    return fig
    
def plot3D_ENU_solutions(solutions):
    
    # Create a plotly figure
    fig = go.Figure()
    
    # Generate the layout 
    fig.update_layout(
        scene=dict(
            xaxis_title="East",
            yaxis_title="North",
            zaxis_title="Up",
            aspectmode="data"
        ),
        #height=900,  # Adjust as needed
        autosize=True,
        plot_bgcolor = "white",
        margin=dict(t=10, b=10, l=280, r=10),
        template="plotly_white",
    )
    
    dates = []
    coordinates = []
    for date,solution in solutions.items():
        if solution is not None:
            dates.append(date)
            coordinates.append(solution["ENU"])
    
    years = [date.year + date.month/12 for date in dates]
    date_strings = [date.strftime("%Y-%m-%d") for date in dates]
    
    if coordinates != []:      
        matrix = 100*np.array(coordinates)
        
        # Define marker size
        marker_size = 3  # Adjust as needed
        
        # Add traces for each coordinate with adjusted marker size and custom colors
        fig.add_trace(go.Scatter3d(x=matrix[:,0], 
                                    y=matrix[:,1], 
                                    z=matrix[:,2],
                                    mode='lines+markers',
                                    marker=dict(
                                        size=marker_size, 
                                        color=years, # Color based on datetime
                                        colorscale='Viridis',  # Choose a colorscale
                                        colorbar=dict(title='Année'),
                                        opacity=0.8
                                    ),
                                    line=dict(
                                        width=marker_size, 
                                        color=years, # Color based on datetime
                                        colorscale='Viridis',  # Choose a colorscale
                                    ),
                                    hovertemplate=(
                                        "x: %{x}<br>" +
                                        "y: %{y}<br>" +
                                        "z: %{z}<br>" +
                                        "date: %{text}<br>" +
                                        "<extra></extra>"  # this removes trace info in hover labels
                                    ),
                                    text=date_strings
                                    ))
    return fig