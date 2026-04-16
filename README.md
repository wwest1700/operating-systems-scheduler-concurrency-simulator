# Operating Systems Scheduler & Concurrency Simulator

This repository contains my completed work for **SYSC 4001 – Operating Systems Assignment 3**, combining both the **scheduler simulation** and **Unix concurrency / synchronization** components into a single portfolio project.

The project demonstrates core operating systems concepts including **CPU scheduling**, **fixed-partition memory management**, **process state transitions**, **shared memory**, and **semaphore-based synchronization** using **C/C++ on Linux**.

---

## Project Overview

This project was completed as part of a 2-person group assignment and is organized into two main parts.

### Part 1 – Scheduler Simulator
This component implements a scheduler simulator for a single-CPU operating system using fixed memory partitions and PCB-style process data structures.

It models:
- process arrivals
- CPU bursts
- I/O events
- memory allocation
- process state transitions

Implemented scheduling algorithms:
- **External Priority** (non-preemptive)
- **Round Robin** with a **100 ms time quantum**
- **Hybrid External Priority + Round Robin** with preemption

### Part 2 – Concurrent Processes in Unix
This component implements a Linux concurrency simulation using multiple processes, shared memory, and semaphores.

It models multiple teaching assistants concurrently accessing shared exam and rubric data while coordinating access to shared resources and handling synchronization correctly.

---

## Repository Structure

```text
.
├── part1-scheduler/
│   ├── source files
│   ├── build.sh
│   ├── input_files/
│   ├── output_files/
│   └── report.pdf
├── part2-concurrency/
│   ├── source files
│   ├── exam files
│   ├── rubric files
│   ├── README / run instructions
│   └── reportPartC.pdf
├── docs/
│   ├── assignment-spec.pdf
│   └── group-submission.pdf
└── README.md
```

---

## Key Concepts Demonstrated

- **CPU scheduling**
- **Round Robin scheduling**
- **Priority scheduling**
- **Process Control Blocks (PCBs)**
- **Process state simulation**
- **Memory partition management**
- **Execution trace logging**
- **Linux process creation**
- **Shared memory communication**
- **Semaphore-based synchronization**
- **Race condition mitigation**
- **Concurrent resource access**

---

## Technologies Used

- **C**
- **C++**
- **Linux / Unix**
- **Git / GitHub**
- **Shared Memory**
- **Semaphores**
- **CPU Scheduling**
- **Memory Management**

---

## How to Build and Run

### Part 1 – Scheduler Simulator

```bash
cd part1-scheduler
chmod +x build.sh
./build.sh
```

Run the desired scheduler implementation from the generated executables or source files in the folder.

### Part 2 – Concurrency Simulation

```bash
cd part2-concurrency
```

Compile and run the program using the instructions included in that folder. The simulation is designed to run with a variable number of concurrent processes provided at runtime.

---

## Highlights

- Built a scheduler simulator supporting **three scheduling algorithms**
- Modeled **process arrivals, I/O activity, CPU execution, and memory allocation**
- Logged **execution state transitions** for simulation analysis
- Implemented a **multi-process Linux synchronization problem**
- Used **shared memory** for inter-process data sharing
- Applied **semaphores** to coordinate access to shared resources
- Combined both assignment parts into one clean, portfolio-ready repository

---

## Assignment Context

This project was completed for **SYSC 4001 – Operating Systems** at **Carleton University**.

The assignment required:
- a scheduler simulator with fixed memory partitions and multiple scheduling strategies
- a concurrent Unix/Linux synchronization solution using shared memory and semaphores
- written analysis of operating systems concepts including virtual memory, page replacement, TLBs, and file systems

---

## Original Repositories

This repository was created as a portfolio version combining the original project components:

- Part 1: `https://github.com/wwest1700/SYSC4001_A3_P1`
- Part 2: `https://github.com/amineldery/SYSC4001_A3P2`

---

## Authors

- **Wyatt West**
- **Amin Eldery**
