# Reservoir Level Control System Using FreeRTOS

An embedded water level control system built on FreeRTOS for real-time monitoring and automatic pump control in reservoir management applications.

---

## About the Project

This project implements a sophisticated reservoir level management system using the FreeRTOS operating system. The system monitors water levels using sensors and automatically controls pumps to maintain desired levels through independent concurrent tasks. The application leverages FreeRTOS multitasking capabilities for reliable, real-time operation.

---

## Technologies Used

- FreeRTOS real-time operating system
- PIC24 microcontroller
- C programming language
- Makefile build system
- Proteus 8 Professional for simulation

---

## Features

- Real-time water level monitoring via sensors
- Automatic pump control based on level thresholds
- Multiple concurrent FreeRTOS tasks for independent operations
- Task synchronization using queues and semaphores
- Low power consumption design
- Robust error handling and failsafe mechanisms

---

## Getting Started

### Prerequisites

- MPLAB IDE or compatible C compiler
- FreeRTOS kernel (included in the project)
- PIC24 development board
- Level sensors and pump actuators
- Proteus 8 Professional for simulation (optional)

### Building the Project

Build using Makefile:
```bash
make clean
make
```

Or use MPLAB IDE by opening the project and selecting Build All.

### Simulation with Proteus

A complete Proteus 8 Professional simulation is included in the Proteus folder for hardware-in-the-loop testing:

1. Open the Proteus project from the Proteus directory
2. Configure the microcontroller with the compiled hex file
3. Run the simulation to verify system behavior
4. Monitor pump activation and level sensor readings in real-time

## User Application (user_app.c)

The core application logic is implemented in user_app.c. The system creates independent FreeRTOS tasks that run concurrently:

- Level Sensor Task: Periodically reads water level from analog sensors and updates a shared level variable
- Pump Control Task: Monitors the water level and activates/deactivates pumps when thresholds are crossed
- Management Task: Provides safety checks, alarm monitoring, and system diagnostics
- Communication Task: Handles data logging or remote monitoring capabilities

Each task operates independently but communicates through FreeRTOS mechanisms like queues and semaphores to ensure thread-safe access to shared resources.

### Configuration Parameters

Key parameters in user_app.c for system tuning:

- Minimum and maximum water level thresholds
- Sensor reading frequency
- Pump activation hysteresis
- Task priorities and stack sizes
- Communication update rates

---

## System Architecture

The system operates with a multi-task approach where:

1. Sensor reading tasks continuously monitor water levels
2. Control tasks evaluate levels against thresholds
3. Actuator tasks command pump operation
4. Monitor tasks track system health and performance

All tasks coordinate through FreeRTOS primitives to prevent race conditions and ensure deterministic behavior.

---

## Building Process

The compilation uses a standard C toolchain with FreeRTOS configuration:

```bash
# View build options
make help

# Build with verbose output
make verbose=1

# Clean build artifacts
make distclean
```

---

## Simulation and Testing

Before deploying to hardware, use Proteus 8 Professional to simulate the complete system:

- Test level sensor inputs at various thresholds
- Verify pump activation/deactivation timing
- Check task synchronization and data consistency
- Validate failsafe mechanisms
- Monitor real-time performance metrics

---

## Schematic Capture

![aaaaaaaasd_page-0001](https://github.com/user-attachments/assets/81fc25d7-7a06-42cd-a1cd-a69b73e9ea1d)

