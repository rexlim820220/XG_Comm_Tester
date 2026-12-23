# XG_Comm_Tester

A lightweight C++17 tool for sending custom commands (CC commands) to **Keyence XG-X Series** vision controllers via TCP/IP and receiving structured alignment data or status responses.

## Features

- **RAII TCP Client** — automatic socket lifecycle management, no resource leaks
- **Receive Timeout** — configurable (default 5 s), prevents infinite blocking
- **Protocol Layer** — clean separation between transport (XgClient) and command encoding/parsing (XgProtocol)
- **Command-Line Interface** — no recompilation needed to change IP, port, or command
- **Structured Response Parsing** — distinguishes Ack / Error / Data responses

## Build

### Prerequisites
- CMake ≥ 3.15
- A C++17 compiler (MSVC 2019+ or MinGW-w64)
- Windows (Winsock2)

### Build (Windows)
```bash
cmake -B build -G "Visual Studio 17 2022"
cmake --build build --config Release
```

Or with any CMake-compatible compiler:
```bash
cmake -B build
cmake --build build
```

## Usage

```
XG_Comm_Tester <ip> <port> <commandId> [p1] [p2] [p3]
```

### Examples

```bash
# Trigger a pipeline (no parameters)
XG_Comm_Tester.exe 192.168.0.10 8500 15

# Send alignment command with parameters
XG_Comm_Tester.exe 192.168.0.10 8500 2 100.5 200.1 0.0
```

### Output

```
Connecting to 192.168.0.10:8500...
Connected.

Sending: CC, 2, +100.500, +200.100, +0.000
Ack: OK (CC)
Data: 100.523, 200.087, -0.012, 0.005
```

## Communication Protocol

| Direction | Format | Example |
|-----------|--------|---------|
| Request | `CC, <id>[, <p1>, <p2>, <p3>]\r` | `CC, 2, +100.500, +200.100, +0.000\r` |
| Ack | `CC\r` or `ER, <code>\r` | `CC\r` |
| Data | `<v1>, <v2>, <v3>, <v4>\r` | `100.523, 200.087, -0.012, 0.005\r` |

Parameters are formatted as signed numbers with 3 decimal places.

## Project Structure

```
src/
├── main.cpp        # Entry point, CLI parsing, I/O
├── XgClient.h      # RAII TCP connection (Winsock2, timeout)
└── XgProtocol.h    # Command building + response parsing (pure functions)
```

## Troubleshooting

| Symptom | Fix |
|---------|-----|
| `connect() failed: 10061` | Controller not reachable — check IP, cable, firewall |
| `connect() failed: 10060` | Timeout — verify TCP/IP Server is enabled on controller |
| `Ack: ERROR code=...` | Command ID not mapped in VisionEditor |
| `Data: (no data / timeout)` | Command doesn't return data, or controller busy |

## Network Configuration

1. Set your PC's IP to the same subnet as the XG-X (e.g., `192.168.0.100`)
2. Ensure the XG-X TCP/IP Server is enabled (VisionEditor → Network → TCP/IP Server)
3. Default port: **8500**

## License

MIT — see [LICENSE](LICENSE).
