# Pi Desk Telemetry

Pi Desk Telemetry is a Raspberry Pi 5 project for a small screen that lives on my desk. The desk view will show indoor temperature and humidity alongside outdoor temperature, with a backlight that adjusts to the room. The commute view will show how many minutes I have before the next departures from my usual stop. A Pomodoro timer will be accessible from either view.

## Why I’m building it

I wanted to get into embedded Linux by building something I’d use every day. I can use it to check how warm my room is, decide when to head out for transit, or start a focus session. Building it also gives me a reason to work through the full path from reading a sensor over I²C to displaying the result on a physical screen. Along the way, I want to learn how to bring up an SPI display, move a button event from the kernel to userspace, and package the application into a bootable Linux image.

## Current progress

The first milestone is a hardware-free C++17 console demo. It feeds simulated temperature, humidity, and light readings into the portable core and prints the brightness mode selected by its light thresholds. The Pomodoro timer and LVGL desktop prototype are the next milestones, followed by the Linux daemon and Raspberry Pi hardware bring-up.

## Planned architecture

- **C++17 core** holds the brightness policy and Pomodoro state so both can be exercised with simulated inputs on a computer.
- **C++17 daemon** will own live state, collect sensor and network data, and exchange snapshots and commands with the dashboard over a Unix socket.
- **C++17 dashboard** will use LVGL with SDL for desktop development and a display backend on the Pi.
- **Linux character driver in C** will expose GPIO button events to userspace after the standard Linux GPIO input path is working.

See [PROJECT.md](PROJECT.md) for the implementation checklist, hardware list, and Buildroot image plan.

## Run the demo

From the project directory, use CMake 3.20 or newer and a toolchain with C and C++17 support. No Raspberry Pi or peripherals are needed for this demo.

**Windows** with Visual Studio 2022 and the Desktop development with C++ workload

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Debug
./build/Debug/desk_demo.exe
```

**Linux** with GCC or Clang and a single-config CMake generator

```sh
cmake -S . -B build
cmake --build build
./build/desk_demo
```

Expected output

```text
Simulated room: 22.4 C, 47% RH, 15 lux
Brightness mode: dim
```
