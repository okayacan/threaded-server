# ThreadedServer

A standalone, cross-platform (Linux/macOS/Windows) concurrent request/response server in modern C++20.

## Features
- Multiple clients connect via TCP.
- Each client handled by its own lightweight session thread (for I/O).
- Server has a shared thread pool for CPU/logic work.
- Thread-safe task queue.
- Simple text protocol:
  - `ADD a b`  → `RESULT <a+b>`
  - `MUL a b`  → `RESULT <a*b>`
  - `ECHO msg` → `RESULT msg`

## Build

```bash
mkdir build
cd build
cmake ..
cmake --build . --config Debug
```

On Windows, run from "x64 Native Tools Command Prompt for VS" and same commands.

## Run

Terminal 1:
```bash
./request_server
# or .\Debug\request_server.exe on Windows/MSVC multiconfig
```

Terminal 2:
```bash
./request_client
# it connects to 127.0.0.1:6000
```

Then type commands like:
```text
ADD 2 3
MUL 4 7
ECHO hello world
```

You'll see responses like:
```text
RESULT 5
RESULT 28
RESULT hello world
```

## Graceful shutdown
Ctrl+C the server. Each client thread will exit after socket close.
