# PDP-8 Simulator

A C implementation of a simulator for the Digital Equipment Corporation (DEC) **PDP-8** 12-bit minicomputer. Built in 2021.

## Features
* Emulates the PDP-8 12-bit architecture and instruction set (Memory Reference, Operate, and IOT instructions)
* Simulates core registers (`AC`, `PC`, `MQ`, `Link`, etc.) and 4K words of magnetic-core memory

## Prerequisites
* **OS:** Windows (compatible with Linux/macOS via standard C libraries)
* **Compiler:** GCC (e.g., via MinGW or Code::Blocks)

## Building and Running

### Using GCC (Command Line)
1. Clone the repository and navigate into the project folder:
   ```bash
   git clone https://github.com
   cd PDP8-simulator
   ```

2. Compile the source files:
   ```bash
   gcc *.c -o pdp8.exe
   ```
   *(Note: If your `.c` files are inside a `src/` folder, use `gcc src/*.c -Iinclude -o pdp8.exe` instead.)*

3. Run the simulator:
   ```bash
   ./pdp8.exe
   ```

### Using Code::Blocks
1. Open `PDP8simulator.cbp` in Code::Blocks.
2. Press **F9** (or go to **Build > Build and run**) to compile and launch the program.

## Usage
1. Launch the executable.
2. Load a program file (e.g., `program.bin` or enter octal instructions manually).
3. Choose whether to run continuously or step through instructions one cycle at a time.

## Project Structure
* `main.c` — Entry point and main execution loop
* `PDP8simulator.cbp` — Code::Blocks project configuration file