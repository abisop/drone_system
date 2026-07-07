# Further Work

1) Real world testing and data collection
2) Improve guidance algorithm


## Q1 — The Conflict. The AI team gives you car position from a real camera: 150ms latency, ±0.8m noise. The control team says their follower needs updates every 50ms or the drone oscillates. These conflict. What questions do you ask each team before writing any code, and how does each answer change your architecture?
> It starts from the goal they are trying to acheive. Eg- What should be the minimum and maximum distance between drone and target
> Reason for oscillations in drone - Change in the control parameters and code if required
> I will try to fix the velocity and acceleration gains.
> If it does not world we will work on maybe modifying the algorithm or try a new guidance strategy 

## Q2 — The Bug. Mid-project you find the car position node is publishing in the wrong coordinate frame. You can fix it in 10 minutes. Do you fix it silently, fix it and tell someone, or report it and wait? Does your answer change 2 hours before a demo?
> It happened while I was working on this project as gazebo and px4/ros2 uses different coordinate system. I fixed it by plotting the orientation.

## Q3 — Your Weaknesses. What are the 3 biggest weaknesses in the system you built? Be specific and quantitative where possible. We will test your system and compare what breaks against what you said would break.
> The drone position is lagging behind the car's position.
> The guidance algorithm do not control velocity and acceleration

## Q4 — One More Week. One change, maximum reliability improvement. What and why?
> Improve visualization and data transform techinques so that team can work upon and improve algorithms. 