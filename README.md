# Pi Desk Telemetry

A Raspberry Pi 5 dashboard with a desk page, a commute page, and a Pomodoro timer available from either page. See [PROJECT.md](PROJECT.md) for the architecture, implementation backlog, and hardware list.

## Run the starter on your computer

Use CMake 3.20 or newer and a toolchain with C and C++17 support. On Windows, use Visual Studio 2022 with the Desktop development with C++ workload. On Linux, use GCC or Clang with your usual CMake build tools.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Debug
./build/Debug/desk_demo.exe
```

On Linux, use `cmake -S . -B build`, then `cmake --build build` with the default single-config generator. Run `./build/desk_demo`.

```text
Simulated room: 22.4 C, 47% RH, 15 lux
Brightness mode: dim
```

The starter is a one-shot C++17 demo that passes a simulated sensor sample through the portable core. The daemon, LVGL dashboard, and Pomodoro timer will also use C++17. The Linux character driver will use C and build separately with Kbuild. Start with Milestone 1 in [PROJECT.md](PROJECT.md).
