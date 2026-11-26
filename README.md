# ALF-EWG — Autonomous Landslide & Flash-Flood Early Warning Grid

A C++ simulation of an autonomous disaster early-warning system that monitors environmental sensor readings, calculates hazard levels, and generates alerts for landslides and flash floods.

## Project Overview

Landslides and flash floods can cause serious damage to life and property. This project demonstrates a sensor-based early warning system that analyzes environmental data and identifies potential disaster risks.

The system uses multiple sensor nodes to collect telemetry, calculate a hazard index, and classify the risk level.

## Features

- Environmental sensor monitoring simulation
- Hazard index calculation
- Risk classification and alert generation
- Object-oriented programming concepts
- Runtime polymorphism using sensor node classes
- Dynamic memory management and deep copying
- Operator overloading
- Custom exception handling
- Binary file handling for incident records
- STL containers, sorting, and algorithms

## Technologies Used

- C++
- Object-Oriented Programming (OOP)
- Standard Template Library (STL)
- File Handling

## Project Structure

```text
ALF-EWG/
│
├── main.cpp
├── DisasterCore.h
├── DisasterCore.cpp
├── README.md
└── incident_history.dat  (generated after execution)
```

## How to Run

### 1. Compile

Make sure a C++ compiler such as GCC is installed.

Open the project folder in VS Code terminal and run:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic main.cpp DisasterCore.cpp -o alf_ewg.exe
```

### 2. Execute

On Windows PowerShell:

```powershell
.\alf_ewg.exe
```

The program processes sensor data, displays hazard information, and saves incident records to a binary file.

## OOP Concepts Demonstrated

- Classes and Objects
- Encapsulation
- Abstraction
- Inheritance
- Multiple and Virtual Inheritance
- Polymorphism
- Constructors and Destructors
- Friend Functions
- Function and Operator Overloading
- Dynamic Memory Management

## Academic Project

This project was developed as part of the **Object-Oriented Programming using C++ (CIC-211)** coursework.

## Disclaimer

This project is an educational simulation and is not a real-world disaster detection or emergency warning system.
