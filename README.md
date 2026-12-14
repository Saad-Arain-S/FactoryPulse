# FactoryPulse

A C++ predictive maintenance tool that analyzes machine sensor data, detects abnormal trends, and predicts how many hours remain before a machine reaches a failure level.

## Problem
Sudden machine breakdowns cost factories time and money. FactoryPulse warns maintenance teams before a failure happens.

## Features
- Generates sample sensor data (temperature, vibration, pressure) for several machines
- Loads readings from a text file (sensors.txt)
- Calculates moving averages and trends from the latest readings
- Predicts time to failure for each machine
- Gives each machine a health score (0-100) and a status: Healthy, Warning or Critical
- Ranks machines by urgency and shows alerts
- Saves a maintenance report (report.txt) with the dashboard and alerts

## How it works
1. Each line in sensors.txt is: machineID,hour,temperature,vibration,pressure
2. The program takes the last 5 readings of each machine and calculates the average and the trend per hour.
3. Time to failure = (danger limit - current average) / trend
4. Health score starts at 100. Points are deducted when a sensor crosses its warning or danger limit, or when failure is predicted within 24 hours.
5. Status: 70 and above is Healthy, 40 to 69 is Warning, below 40 is Critical.

## C++ concepts used
Structs, vectors, maps, file handling, string parsing, sorting, functions, loops and conditions.

## How to run
1. Install a C++ compiler (g++).
2. Compile the program:

```
g++ main.cpp -o factorypulse
```

3. Run it:

```
factorypulse.exe
```

4. In the menu, use option 1 to generate sample data, option 2 to load it, then options 3, 4 and 5 for the dashboard, alerts and report.

## Author

Saad Arain
