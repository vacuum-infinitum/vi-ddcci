# vi-ddcci

**Fast, lightweight Linux CLI utility for controlling external monitor settings (brightness, contrast, color presets, input source) over `DDC/CI` and `MCCS`.**

*Once upon a time I got tired of reaching over and pressing buttons on monitors to change settings.  
So I decided to create a lightweight, multi-threaded C application based on the VESA `DDC/CI` specification so that my hands could rest peacefully on the keyboard.*

- [Features](#features)
- [Limitations](#limitations)
- [Execution Examples](#execution-examples)
- [Comparison with `ddcutil`](#comparison-with-ddcutil)
- [How It Works](#how-it-works)
- [About Caching](#about-caching)
- [Build from Source](#build-from-source)
- [Similar Drivers, Applications, and Libraries](#similar-drivers-applications-and-libraries)

## Features

- **Fast Execution with Persistent EDID-Keyed Caching:** Caches slow `ACCESS.bus` capability strings on disk, validated against each display's `EDID Base Block` MD5 hash so repeated invocations execute in milliseconds.
- **Multi-Threaded Probing & Control:** Probes and updates multiple `/dev/i2c-*` displays concurrently across worker threads.
- **Relative VCP Adjustments:** Supports `+val` and `-val` increments/decrements in raw VCP units for `Continuous` controls (clamped to `[0..{max}]`) and circular ring-cycling for `Non-Continuous` controls.
- **Spec-Compliant Safety Validation:** Verifies VCP command support, read/write permissions, continuous ranges, and discrete non-continuous values against the monitor's MCCS capabilities before writing.
- **Zero External Runtime Dependencies:** Written in C17 using only the Linux `i2c-dev` kernel interface and standard system libraries.

## Limitations

This application works **only** with monitors that **fully (or mostly)** conform to the **latest VESA** specifications related to:

```text
DDC     - Display Data Channel
E-DDC   - Enhanced Display Data Channel
EDID    - Extended Display Identification Data
E-EDID  - Enhanced Extended Display Identification Data
DDC/CI  - Display Data Channel Command Interface
MCCS    - Monitor Control Command Set
```

- **No vendor-specific workarounds** for non-standard firmware quirks.
- **Does not work with laptop internal displays** (eDP/LVDS panels do not expose DDC/CI over I2C).
- **MCCS Table VCP commands** are not implemented yet.
- **Nested sub-values in `vcp()` capability entries** (such as `DC(00(00 10 13) 01 02)`) are undocumented vendor extensions outside the VESA DDC/CI and MCCS specifications and are intentionally ignored.

## Execution Examples

```bash
# Discover all DDC/CI displays (add -v for DDC type, EDID metadata, and capabilities summary)
vi-ddcci --probe
vi-ddcci --probe -v

# Inspect supported commands, VCP opcodes, and value ranges
vi-ddcci --caps -v

# Get or set brightness (VCP 0x10) using built-in aliases
vi-ddcci --brightness -d42
vi-ddcci -b75 -d42

# Relatively adjust continuous controls (clamped to [0..{max}])
vi-ddcci --brightness=+10
vi-ddcci --contrast=-5 -d6

# Cycle through discrete values on non-continuous controls (ring-cycling)
vi-ddcci --color-preset=+1
vi-ddcci --vcp=0x60=-1

# Query or update multiple features across specific monitors in one command
vi-ddcci --brightness --contrast --color-preset -d6 -d9

# Bypass cache and capability/range checks for unlisted VCP opcodes
vi-ddcci --vcp=0x60=0x11 --force
```

## Command Reference

### Commands

| Flag | Description |
| :--- | :--- |
| `--probe` | List `/dev/i2c-*` buses supporting DDC/CI (includes DDC type, EDID metadata, and capabilities summary with `-v`) |
| `--caps`, `--capabilities` | Print raw DDC/CI capability strings (parsed commands, VCP opcodes, and value ranges with `-v`) |
| `--vcp=<code[=val]>` | Get or set VCP feature `<code>` (hex or decimal); prefix `<val>` with `+` or `-` for relative adjustment |

### Command Aliases

| Flag | Equivalent |
| :--- | :--- |
| `-l`, `--luminance[=[+\|-]<val>]` | `--vcp=0x10[=[+\|-]<val>]` (Luminance / Brightness) |
| `-b`, `--brightness[=[+\|-]<val>]` | `--vcp=0x10[=[+\|-]<val>]` (Luminance / Brightness) |
| `-c`, `--contrast[=[+\|-]<val>]` | `--vcp=0x12[=[+\|-]<val>]` (Contrast) |
| `-s`, `--color-preset[=[+\|-]<val>]` | `--vcp=0x14[=[+\|-]<val>]` (Select Color Preset) |
| `-a`, `--display-application[=[+\|-]<val>]` | `--vcp=0xDC[=[+\|-]<val>]` (Display Application Mode) |

### Options

| Flag | Description |
| :--- | :--- |
| `-d`, `--device=<num>` | Target `/dev/i2c-<num>`; repeatable (default: all DDC/CI displays) |
| `-j`, `--jobs=<num>` | Maximum concurrent worker threads (default: CPU core count) |
| `-f`, `--force` | Bypass capabilities cache and VCP capability/range safety checks |
| `-v`, `--verbose` | Show detailed output (EDID info, VCP names, and supported value ranges) |
| `--no-cache` | Disable reading and writing the capabilities cache |
| `--cache-prefix=<dir>` | Base directory for capabilities cache (default: `$XDG_CACHE_HOME` or `~/.cache`) |
| `-L`, `--log-level=<lvl>` | Set log verbosity (`off\|0`, `err\|1`, `wrn\|2`, `inf\|3`, `dbg\|4`, `trc\|5`) |
| `-Q`, `--log-quiet` | Suppress all log messages regardless of log level |
| `-V`, `--version` | Print version and build revision |

## Comparison with `ddcutil`

[`ddcutil`](https://github.com/rockowitz/ddcutil) is the established, full-featured DDC/CI utility on Linux. `vi-ddcci` is built as a lightweight, minimal-dependency alternative focused on speed and strict VESA specification compliance:

| Feature | `vi-ddcci` | `ddcutil` |
| :--- | :--- | :--- |
| **Warm Execution Latency** | **Fast (~50–100 ms)** via EDID-MD5 capability caching | Slower (~1–3 s) unless `--bus` and `--noverify` are passed |
| **Multi-Monitor Execution** | Operates on **all** DDC/CI monitors by default (`-d` to filter); runs in parallel | Operates on **one** display per invocation (`--display N`) |
| **Runtime Dependencies** | **None** (pure C17 + Linux `i2c-dev`) | `glib2`, `libusb`, `libdrm`, `kmod`, `udev`, etc. |
| **Hardware Compatibility** | **Strict VESA DDC/CI & MCCS** monitors over I2C only | Extensive vendor quirk workarounds, Table VCPs, and USB-HID monitors |
| **Caching Safety** | Validated per-bus via 128-byte `EDID Base Block` MD5 hash | Optional capabilities cache (`--enable-capabilities-cache`) |

**When to choose `vi-ddcci`:** You want a fast, zero-dependency CLI for hotkey scripts or multi-monitor setups using standard-compliant displays.  
**When to choose `ddcutil`:** You have a monitor with non-standard DDC/CI firmware quirks, need MCCS Table commands, or use a USB-connected display (e.g., Apple Studio Display).

## How It Works

### Prerequisites

1. Load the [`i2c-dev`](https://www.kernel.org/doc/Documentation/i2c/dev-interface) kernel module (`modprobe i2c-dev`).
2. Grant your user read/write permissions to `/dev/i2c-*` device nodes (typically via the `i2c` group and a `udev` rule).

### 1. Discover `DDC` and `E-DDC` I2C Buses

`DDC` and `E-DDC` are I2C-based protocols used on the bidirectional channel between host and display for `EDID` transport. `vi-ddcci` probes each `/dev/i2c-*` interface that supports `I2C_FUNC_I2C`:

1. **`DDC` capability (`0xA0`):** Attempts to write word offset `0x00` to 7-bit address `0x50` (`0xA0`). If this fails, the bus is not connected to a spec-compliant monitor.
2. **`E-DDC` capability (`0x60`):** Attempts to write segment pointer `0x00` to 7-bit address `0x30` (`0x60`). If this fails, the monitor is classified as `DDC`; otherwise, it is classified as `E-DDC`.

For each detected display, the 128-byte `EDID Base Block` is read, checksum-verified, and used as a hardware identifier for caching.

### 2. Verify `DDC/CI` Support & Parse Capabilities

Not every `DDC`/`E-DDC` monitor implements `DDC/CI`. `vi-ddcci` requests the **ACCESS.bus** `capabilities string` from virtual address `0x6E` (`0x37`). Because reading capabilities over 100 kHz I2C takes ~0.5–1.5 seconds per display, the raw string is cached on disk and loaded automatically on subsequent runs.

Per **DDC/CI Standard v1.1 (Section 6.7.3)** and **MCCS Standard v2.2a**, the parsed `capabilities string` must contain these mandatory entries:

```text
prot()      - Protocol class
type()      - Display type
model()     - Display model
cmds()      - List of supported VCP command codes in ASCII hex
vcp()       - List of supported VCP operation codes in ASCII hex, including
              supported discrete values for non-continuous opcodes
mccs_ver()  - Supported version and revision of the MCCS standard
```

### 3. Execute Safe `VCP` Operations

Currently supported VCP commands:

- `Get VCP Feature` (`0x01` / `0x02`)
- `Set VCP Feature` (`0x03`)

Unless `--force` is passed, `vi-ddcci` enforces the following checks before executing commands:

- The target opcode must be advertised in the monitor's `vcp()` capabilities entry.
- `get` requests are blocked for `Write Only` opcodes; `set` requests are blocked for `Read Only` opcodes.
- Values passed to `set` are validated and resolved by function type:
  - **`Continuous`:**
    - Absolute (`=<val>`): Value must fall within `[0..{max}]`, where `{max}` is queried from the monitor via `Get VCP Feature`.
    - Relative (`=+<val>` / `=-<val>`): Adds or subtracts `<val>` raw VCP units from the monitor's current value, clamped to `[0..{max}]`.
  - **`Non-Continuous`:**
    - Absolute (`=<val>`): Value must match one of the discrete values listed for that opcode in `vcp()` (if the monitor omits discrete values in `vcp()`, validation passes through).
    - Relative (`=+<val>` / `=-<val>`): Steps forward or backward by `<val>` positions through the discrete values listed in `vcp()` as a circular ring.

## About Caching

For each `/dev/i2c-*` interface connected to a `DDC/CI`-capable monitor, `vi-ddcci` stores a cache entry at `{cache-prefix}/vi-ddcci-cache/i2c-<num>`, where `{cache-prefix}` is resolved in the following priority order (highest to lowest):

1. CLI option `--cache-prefix=<dir>`
2. Environment variable `VI_DDCCI_CACHE_PREFIX`
3. Environment variable `XDG_CACHE_HOME` (e.g., `~/.cache`)
4. `$HOME/.cache` (created automatically if missing)
5. Environment variable `TMPDIR`
6. `/tmp`

If none of these locations are accessible (or if `--no-cache` is passed), caching is disabled.

Each cache entry directory contains:

- `base-edid-md` — **MD5** hex digest of the monitor's 128-byte `EDID Base Block` (automatically invalidates the cache if a different monitor is connected to the same bus)
- `capabilities` — Raw `capabilities string` retrieved from the monitor

### Cache Directory Layout

```text
~/.cache
└── vi-ddcci-cache
    ├── i2c-0
    │   ├── base-edid-md
    │   └── capabilities
    ├── i2c-2
    │   ├── base-edid-md
    │   └── capabilities
    └── ...
```

## Build from Source

This repository uses Git submodules for its header-only helper libraries [`vi-lib`](https://gitlab.com/vacuum-infinitum/vi-lib) and [`vi-log`](https://gitlab.com/vacuum-infinitum/vi-log).

### Minimal Requirements

- C compiler with `gnu17` support (`gcc` or `clang`)
- `cmake` `3.17` or higher
- `make` or `ninja`

### Build with CMake & Make

```bash
git clone --recursive https://gitlab.com/vacuum-infinitum/vi-ddcci.git
cd vi-ddcci
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

### Build with Ninja Helper Script

```bash
git clone --recursive https://gitlab.com/vacuum-infinitum/vi-ddcci.git
cd vi-ddcci
./scripts/cmake_ninja_build.sh Release
```

## Similar Drivers, Applications, and Libraries

- [`ddcci-driver-linux`](https://gitlab.com/ddcci-driver-linux/ddcci-driver-linux) — Linux kernel driver exposing DDC/CI monitors as backlight/sysfs devices
- [`ddcutil`](https://github.com/rockowitz/ddcutil) — Feature-rich Linux DDC/CI CLI utility and C library
- [`ddc-i2c-rs`](https://github.com/arcnmx/ddc-i2c-rs) — Rust library for DDC/CI over I2C

## License

Licensed under the [MIT License](./LICENSE).
