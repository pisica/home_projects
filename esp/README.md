# arduino-cli cheatsheet

Basic commands for building, flashing, and monitoring sketches with
[arduino-cli](https://arduino.github.io/arduino-cli/).

## Boards & cores

```bash
arduino-cli board list          # list connected boards and their serial ports
arduino-cli board listall       # list all known board names/FQBNs
arduino-cli core list            # list installed board packages
arduino-cli core install <id>    # e.g. arduino-cli core install esp8266:esp8266
```

## Build

```bash
arduino-cli compile --fqbn <fqbn> <sketch-dir>
```

## Upload

```bash
arduino-cli upload -p <port> --fqbn <fqbn> <sketch-dir>

# compile + upload in one step
arduino-cli compile --fqbn <fqbn> --upload -p <port> <sketch-dir>
```

## Listen to a board's serial output

```bash
arduino-cli monitor -p <port> -c baudrate=<baud>
```

Exit with `Ctrl+C`.

## Libraries

```bash
arduino-cli lib list             # list installed libraries
arduino-cli lib search <name>    # search the library index
arduino-cli lib install <name>   # install a library
```

# `build` script cheatsheet

This repo has a `build` helper at the root (`esp/build`) that wraps
`arduino-cli compile`/`upload` so you don't have to pass an FQBN or hunt
for the port yourself.

## Setup

```bash
source activate   # sets ESP_HOME and puts `build` on PATH, once per shell
```

## Usage

```bash
build [options] <sketch-dir>
```

`<sketch-dir>` is a path to a folder containing a `.ino` sketch file —
relative to your current directory, or absolute.

| Flag | Purpose |
| --- | --- |
| `-c`, `--compile` | Compile the sketch |
| `-f`, `--flash` | Flash to a connected ESP (auto-detects the port if only one is plugged in) |
| `-p`, `--port <port>` | USB port to flash, e.g. `/dev/ttyUSB0` |
| `-h`, `--help` | Show usage |

Flags can go before or after `<sketch-dir>`, but flags-first is the
convention this help text and the examples below use.

```bash
build -c backyard_irrigation/transmitter                     # compile only
build -f backyard_irrigation/transmitter                     # flash only (uses existing build)
build -c -f backyard_irrigation/transmitter                  # compile then flash
build -c -f -p /dev/ttyUSB0 backyard_irrigation/transmitter
```
