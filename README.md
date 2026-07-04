## Prerequisites:

- Docker Installed


## Instructions to Reproduce the simulation
> Befor Proceeding Install docker and login into your account 

1) Installation

2) Run the simulation
    > ros2 launch drone_system full_stack.launch.py


2) Plot - tools/plot_run.py 

    > Generates from a log file:  
    > Drone XY path vs. car XY path  
    > Message arrival rate over time  
    > Gazebo real-time factor over time  
    > Drone altitude over time  


## Tests 

| Failure | Required Response |
|---|---|
| Car Position stops arriving (>200ms gap) | Drone hovers, error logged with timestamp |
| PX4 fails to arm | Retry 3 times, then shut down cleanly | 
| Position update jumps >5m in one step | Discard, log warning, hold last valid position |
Gazebo real-time factor drops below 0.8 | Log warning every 5 secons until it recovers

> All thresholds live in config/params.yaml. Nothing hardcoded.






