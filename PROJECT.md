# Pi Desk Telemetry project plan

## What the finished device does

- **Desk** shows room temperature and humidity, outdoor temperature over Wi-Fi, and whether a reading is stale or unavailable.
- **Commute** shows the next departures for a configured stop and direction. Each departure shows route, destination, countdown, and whether the time is live or scheduled.
- **Focus** offers start, pause, resume, and reset from either page. The timer keeps running through page changes and network outages.
- **Brightness** follows ambient light on both pages. The display has a readable minimum brightness, and the last working setting survives temporary sensor errors during a session.

## Architecture

```text
I2C sensor adapters ─┐
Weather/transit HTTP ├──> deskd ───── Unix socket ─────> LVGL dashboard
Input adapter ───────┘      │                            │
                            ├─ portable C++17 core       └─ SDL or Pi display
                            └─ backlight adapter

Optional kernel module ── /dev/desk-events ──> input adapter
```

| Boundary | Responsibilities |
|---|---|
| Portable C++17 core, `src/core/` | Domain state and policy for brightness, reading freshness, departures, and the Pomodoro timer. Accept readings, commands, and clock values as inputs. Keep LVGL, Linux headers, and network libraries out of this layer. |
| C++17 daemon, planned `src/daemon/` | Own the live state and wire adapters to it. Use RAII for sockets and device handles. Schedule samples and refreshes, publish snapshots, accept UI commands, and serialize updates through one state owner. Keep HTTP work off the command and timer path. |
| Adapters, `src/adapters/` | Translate fixtures or device reads, provider responses, clocks, input events, and backlight writes. Normalize data before handing it to the core. |
| C++17 dashboard, planned `src/ui/` | Manage page state in C++ and call LVGL's C API for widgets. Render the same pages with SDL on a computer and a Pi display backend. Use a fixture source first and an IPC client later. Keep widget updates on the LVGL thread. |
| C kernel module, planned `kernel/` | Build the optional character driver separately with Linux Kbuild and matching kernel headers. The daemon consumes events through `/dev/desk-events`. Keep the userspace GPIO path available for bring-up and diagnosis. |
| Deployment, planned `packaging/` | Hold Raspberry Pi OS service files and the later Buildroot external tree. |

Use newline-delimited JSON over a Unix socket for the Linux IPC path. Start with a full snapshot on connect, a protocol version, and a small command set for the timer and page selection. Include last-success timestamps and availability in snapshots. Cap messages, validate commands, restrict the socket to the dashboard user or group, and reconnect after daemon restarts. Keep demo fixtures usable when IPC is unavailable on the Windows host.

Pass monotonic time to the core for the focus timer and freshness checks. Derive transit countdowns from absolute departure times and wall-clock time, clamp at zero, and expire past departures. Weather and transit refresh independently with bounded timeouts and retry backoff, preserving last successful data and showing its age.

## Implementation backlog

### 1. First desktop slice — computer only

- [x] Set up the CMake target, portable core, fixture adapter, and console demo.
- [ ] Add a second fixture for bright conditions and a fixture for unavailable inputs. Give temperature/humidity and lux independent validity before wiring separate sensors.
- [ ] Implement the Pomodoro state machine in C++17. Pass in `std::chrono::steady_clock::time_point` values from the caller so you can exercise start, pause, resume, reset, and reaching zero without waiting in real time.
- [ ] Add filtering or a minimum dwell time to the starter brightness hysteresis. Check that brief shadows and readings near the thresholds leave the mode stable.
- [ ] Add canned weather and transit snapshots with fresh, stale, empty, and unavailable cases.
- [ ] Run LVGL with SDL, pin its version, and render Desk and Commute pages from fixtures. Add keyboard navigation and the shared timer control. Preview at 320 × 240 to check whether the proposed SPI panel has enough room.

**Done when** both pages work offline on the computer, the timer survives several page changes, and the fixture scenarios are visible in the UI. [LVGL SDL documentation](https://lvgl.io/docs/open/9.5/integration/pc/sdl)

### 2. Background daemon — Linux host or headless Pi

- [ ] Build the daemon on a Linux environment or on the Pi over SSH. Start it with the same fixtures.
- [ ] Add the Unix socket server and a small command-line client. Exercise daemon restart and UI reconnection before hooking up networking.
- [ ] Connect the LVGL IPC client. Verify that rendering and timer commands stay responsive while updates are delayed.
- [ ] Add a weather adapter using a configured location. Identify your transit agency and check fixed stop IDs, direction, authentication, live data, and polling rules. Implement one agency after validating its feed with a fixture. Use scheduled labels when scheduled data is all the agency offers.
- [ ] Add a Raspberry Pi OS systemd unit, service user, and scoped permissions. Check logs, startup with Wi-Fi down, and socket recovery after a restart.

**Done when** the Linux daemon serves both pages and the focus timer still works while the network sources are unavailable.

### 3. Serial console, sensors, and input — first hardware session

- [ ] Keep your current Raspberry Pi OS card as the known-good card. When ready for board experiments, boot a fresh Raspberry Pi OS image on the spare card. Get SSH working and record the OS and kernel versions.
- [ ] Connect a USB-to-UART interface to the Pi 5 dedicated debug connector. Enable the console according to the Pi docs and capture a boot log.
- [ ] Wire and verify each I²C breakout individually, then run both together. Use a driver interface supported by the running kernel or a userspace I²C adapter as appropriate. Check error handling by starting once with each sensor disconnected. Position the room sensor away from the Pi and display heat.
- [ ] Add one debounced button through the Linux GPIO character-device API using libgpiod. Give it one job first, such as focus start/pause. Add a rotary encoder after the button path works.

**Done when** the Pi boots headless and streams real local readings and button events while the dashboard still runs with fixture input on the computer. [Raspberry Pi UART configuration](https://www.raspberrypi.com/documentation/computers/configuration.html) · [Raspberry Pi Debug Probe](https://www.raspberrypi.com/documentation/microcontrollers/debug-probe.html)

### 4. SPI TFT and ambient dimming — after selecting a panel

- [ ] Record the exact panel SKU, controller, dimensions, pinout, and backlight control method. Verify Linux/Pi 5 support and check GPIO assignments against the sensors and button.
- [ ] Enable SPI and bring up the panel with a test pattern. Verify orientation, pixel offsets, and color order. Use a logic analyzer if needed to inspect chip select, clock, data, and data/command.
- [ ] Use LVGL's DRM or framebuffer backend if the kernel exposes the panel that way. For a panel driven from userspace, implement the LVGL flush callback against its SPI interface. Assign the panel to one driver path.
- [ ] Connect the daemon brightness policy to supported backlight controls and validate dark-to-bright transitions with the sensor in its final position.

**Done when** both pages and the timer work on the physical display, and room light changes drive measurable backlight changes.

### 5. Linux character driver — after userspace input works

- [ ] Register a small out-of-tree misc device in C. Add a Kbuild file and build against headers that match the Pi kernel. Begin with a synthetic event and a userspace reader.
- [ ] Define a versioned fixed-width event record. Add a bounded queue, blocking reads, `O_NONBLOCK` behavior, and `poll()` readiness. Document what happens when the queue fills.
- [ ] Connect one real GPIO button via a device-tree binding and GPIO descriptor, then swap in the daemon's character-device adapter. Give the line a single owner in each configuration.
- [ ] Verify presses, idle reads, queue overflow, and safe teardown. Document which parts Linux already provides and what the custom module demonstrates.

**Done when** a physical press travels from an interrupt to a userspace reader and triggers the focus action. [Linux misc device API](https://docs.kernel.org/driver-api/misc_devices.html)

### 6. Appliance OS and portfolio

- [ ] Use Buildroot for the first custom image. On a Linux build host, pin a release and start from `raspberrypi5_defconfig`. Boot it on the spare card and confirm the serial console before adding project packages.
- [ ] Create a `BR2_EXTERNAL` tree with project packages, kernel configuration and overlays, and init scripts. Include the required Wi-Fi firmware, time sync, and CA certificates for HTTPS. Use the init system selected by the image.
- [ ] Verify cold boot, daemon and UI startup, offline focus behavior, and recovery when Wi-Fi returns. Record the image build and flash procedure. Consider Yocto later if writing and maintaining a layer is part of your learning goal.
- [ ] Publish an architecture diagram, wiring table, build steps, simulator screenshot, photo or short demo, and any timing or bus measurements you actually captured. Show one failure case and its recovery.

**Done when** you can rebuild and boot the appliance from the documented configuration and show both modes in a portfolio demo. [Buildroot Raspberry Pi notes](https://github.com/buildroot/buildroot/blob/master/board/raspberrypi/readme.txt) · [Buildroot manual](https://buildroot.org/downloads/manual/manual.html)

## Parts to buy in stages

| Stage | Parts | What to check |
|---|---|---|
| Start today | Computer | The console starter and LVGL simulator need no Pi accessories. |
| Pi bring-up | Second microSD card, card reader if needed, Pi 5 USB-C power supply if you lack one | A 32 GB card is a practical starting size. Keep the cards labeled and verify the target before flashing. Raspberry Pi's 27 W supply is the straightforward choice if buying one. |
| Sensor bench | SHT40 temperature/humidity breakout and VEML7700 light breakout | Pick 3.3 V-compatible breakouts with presoldered breadboard headers or matching JST-SH/Qwiic leads. Both can use the same I²C bus. |
| Wiring and input | Solderless breadboard, female-to-male Dupont leads, male-to-male leads, one breadboard push button | Female-to-male connects the Pi header to the breadboard. Male-to-male connects points on the breadboard. A rotary encoder with a push switch can come later. A resistor assortment is useful for prototyping. |
| Serial | Raspberry Pi Debug Probe or a 3.3 V USB-to-TTL UART adapter with a compatible three-pin JST-SH lead | The Pi 5 primary console is on its dedicated debug header. Match signal levels and ground, and use the Pi's own power supply. |
| Display | One 3.3 V logic SPI TFT, with a documented controllable backlight | A 320 × 240-class panel is a starting point. Check the exact SKU for Pi 5 bring-up and dimming support before buying. The official Raspberry Pi Touch Display uses DSI and would be a separate display path. |
| Debugging | Optional USB logic analyzer with clips and decoding software | Useful for I²C and UART right away. For SPI, choose a sample rate appropriate to the clock you plan to capture, or slow SPI during diagnosis. |

[Raspberry Pi 5 hardware documentation](https://www.raspberrypi.com/documentation/computers/sbcs.html) · [SHT40 breakout](https://www.adafruit.com/product/4885) · [VEML7700 breakout guide](https://learn.adafruit.com/adafruit-veml7700)
