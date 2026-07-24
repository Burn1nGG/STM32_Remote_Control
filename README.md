# STM32 Remote Control

STM32 Remote Control is a Qt 6 desktop application for working with STM32 DT-06 devices over TCP. It can act as a TCP server for the device or for external clients, parse raw protocol data, and forward traffic through a local bridge on port 5001.

## What it does
- Accepts connections from a DT-06 device or any TCP client
- Receives and logs raw bytes as text or hexadecimal
- Parses protocol packets and shows packet details
- Sends heartbeat/hello packets and custom payloads
- Supports variable editing and write commands for remote control
- Bridges data received from local port 5001 to the connected DT-06 device

## Build
Requirements:
- CMake 3.16+
- Qt 6 with Core, Gui, Widgets, and Network modules

Build steps:
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Run tests:
```bash
ctest --test-dir build -C Release --output-on-failure
```
