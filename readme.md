# vi-ddcci

*Once upon a time I got tired of reaching over and pressing buttons on monitors to change settings.\
So I decided to create a lightweight application based on the `DDC/CI` specification so that my hands could rest peacefully on the keyboard.*

- [limitations](#limitations)
- [how it works](#how-it-works)
- [build from source](#build-from-source)
- [about caching](#about-caching)
- [similar drivers/applications/libraries](#similar-driversapplicationslibraries)

## limitations

This application works **only** with monitors that **fully (or mostly)** conform to the **latest VESA** specifications related to:

  ```
  DDC     - Display Data Channel
  E-DDC   - Enhanced Display Data Channel
  EDID    - Extended Display Identification Data
  E-EDID  - Enhanced Extended Display Identification Data
  DDC/CI  - Display Data Channel Command Interface
  MCCS    - Monitor Control Command Set
  ```

**There will be no workarounds for non-standard situations.**

**It does / will not work with laptop displays.**

**Table commands from VCP are not implemented yet.**

## how it works

### prerequisites

Load [`i2c-dev`](https://www.kernel.org/doc/Documentation/i2c/dev-interface) module.\
Grant user a permission to access `/dev/i2c-*` device interfaces.

### find `I2C` device interfaces that support `DDC` or `E-DDC` for communications with monitors

`DDC` and `E-DDC` are an `I2C`-based protocols that are used on a bidirectional data channel between the host and display.\
One of their main purposes is `EDID` data transport. This functionality can be exploited to detect `/dev/i2c-*` device interfaces associated with monitors.

Probe each device through `/dev/i2c-*` interface for:

  1. `DDC capability` by trying to write `0x00` at address `0xA0`\
     essentially requesting to set the **word offset** to `0x00` for the next `DDC Read` operation.\
     *if this step fails either **interface is not associated** with any monitor, or **it doesn't conform** to specifications*\
     *otherwise **it is maybe associated** with a `DDC type` monitor*

  2. `E-DDC capability` by trying to write `0x00` at address `0x60`\
     essentially requesting to set the **segment pointer** to `0x00` for the next `E-DDC Read` operation.\
     *if this step fails **interface is associated** with a `DDC type` monitor*\
     *otherwise **it is associated** with `E-DDC type` monitor*

From each found device `EDID Base Block` will be requested, and used later as a *monitor-identifier* for caching.

### test `DDC/CI` support on devices with `DDC` or `E-DDC`

Not all `DDC/E-DDC` monitors support `DDC/CI`.\
Easiest way to check is to request **ACCESS.bus** `capabilities string`, this operation is time consuming,\
that's why received string will be cached, and in subsequent executions this step will be omitted in favor of loading from cache.

According to **DDC/CI Standard v1.1 section 6.7.3** and **Monitor Control Command Set Standard v2.2a** \
`capabilities string` must have following **mandatory** entries:

  ```
  prot()      - protocol class
  type()      - display type
  model()     - display model
  cmds()      - list of supported VCP command codes in ASCII
  vcp()       - list of supported VCP operation codes in ASCII,
                also contains a list of the supported values
                for each non-continuous VCP operation code
  mccs_ver()  - supported version and revision of the MCCS standard
  ```

### execute VCP commands on each or one of the monitors

At the moment only two `VCP` commands on operation codes are supported:

  - `get VCP`
  - `set VCP`

For both of them there are safety checks in place:

  - only operation codes from `vcp()` section of `capabilities string` are allowed
  - user can't execute `get` command for `write only` operations
  - user can't execute `set` command for `read only` operations
  - values provided by user for `set` command are validated depending on operation function:
    - for `continuous` functions value must be\
      in range `[0..{max}]` where `{max}` is requested from a monitor via `get` command
    - for `non-continuous` functions value must be\
      one of the values specified in `vcp()` section of `capabilities string`,\
      if no values were found in `capabilities string` then user should pray before executing `set` :)

Most of these checks are based on the operation descriptions from **Monitor Control Command Set Standard v2.2a**.

## build from source

This repository uses **git-submodules** for required headers-only libraries [`vi-lib`](https://gitlab.com/vacuum-infinitum/vi-lib.git) and [`vi-log`](https://gitlab.com/vacuum-infinitum/vi-log.git).

### minimal required environment:

  - `C compiler` with support of `gnu17` or higher
  - `cmake` version `3.17` or higher
  - `make` or `ninja`

### build using raw commands and make:

  ```bash
  git clone --recursive https://gitlab.com/vacuum-infinitum/vi-ddcci.git
  cd vi-ddcci
  mkdir -p build
  cmake -B build -DCMAKE_BUILD_TYPE=Release
  cmake --build build
  ```

### build using script and ninja:

  ```bash
  git clone --recursive https://gitlab.com/vacuum-infinitum/vi-ddcci.git
  cd vi-ddcci
  ./scripts/cmake_ninja_build.sh Release
  ```

## about caching

For each `/dev/i2c-*` device interface associated with monitors that supports `DDC/CI` \
will be created a cache entry with path `{cache-pefix}/vi-ddcci/i2c-*`,\
where `{cache-prefix}` is one of the following (highest priority to lowest):

  - provided by user via CLI option `-X, --cache-prefix=<dir>`
  - provided by user via environment variable `VI_DDCCI_CACHE_PREFIX`
  - provided by environment variable `TMPDIR` if present
  - defaults to `/tmp` if present

If none of the options are available caching will be disabled.

Each cache entry contains following properties:

  - `base-edid-md` - **MD5** hash of `EDID Base Block` for identification
  - `capabilities` - raw `capabilities string` received from a monitor

### cache structure example:

  ```
  tmp
  '-- vi-ddcci
      |-- i2c-0
      |   |-- base-edid-md
      |   '-- capabilities
      |
      |-- i2c-2
      |   |-- base-edid-md
      |   '-- capabilities
      |
      '-- ...
  ```

## execution examples

  ```bash
  # display all `I2C` device interfaces that support `DDC/CI`
  vi-ddcci --probe

  # display capabilities for all `I2C` device interfaces that support `DDC/CI`
  # with descriptions of VCP commands and VCP operation codes
  vi-ddcci --capabilities --verbose

  # display current value of brightness (luminance) for monitor associated with
  # device interface /dev/i2c-42
  vi-ddcci --vcp=0x10 --device=42
  # or using aliases
  vi-ddcci --brightness -d42

  # set new value of contrast for monitors associated with device interfaces
  # /dev/i2c-6 and /dev/i2c-9, and display description of VCP opertion code
  vi-ddcci -c100 -d6 -d9 -v

  # display current value of multiple features for all monitors
  vi-ddcci --vcp=0x10 --contrast --color-preset
  ```

## similar drivers/applications/libraries

  - [`ddcci-driver-linux`](https://gitlab.com/ddcci-driver-linux/ddcci-driver-linux)
  - [`ddcutil`](https://github.com/rockowitz/ddcutil)
  - [`ddc-i2c-rs`](https://github.com/arcnmx/ddc-i2c-rs)
