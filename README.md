# vscpl1drv-tinycan

![License](https://img.shields.io/badge/license-MIT-blue.svg)
[![Linux](https://github.com/grodansparadis/vscpl1drv-tinycan/actions/workflows/build-linux.yml/badge.svg?branch=master)](https://github.com/grodansparadis/vscpl1drv-tinycan/actions/workflows/build-linux.yml?query=branch%3Amaster+is%3Asuccess)
[![Raspberry Pi arm64](https://github.com/grodansparadis/vscpl1drv-tinycan/actions/workflows/build-raspberry-pi-arm64.yml/badge.svg?branch=master)](https://github.com/grodansparadis/vscpl1drv-tinycan/actions/workflows/build-raspberry-pi-arm64.yml?query=branch%3Amaster+is%3Asuccess)
[![Raspberry Pi armhf](https://github.com/grodansparadis/vscpl1drv-tinycan/actions/workflows/build-raspberry-pi-armhf.yml/badge.svg?branch=master)](https://github.com/grodansparadis/vscpl1drv-tinycan/actions/workflows/build-raspberry-pi-armhf.yml?query=branch%3Amaster+is%3Asuccess)
[![Windows](https://github.com/grodansparadis/vscpl1drv-tinycan/actions/workflows/build-windows.yml/badge.svg?branch=master)](https://github.com/grodansparadis/vscpl1drv-tinycan/actions/workflows/build-windows.yml?query=branch%3Amaster+is%3Asuccess)
[![Project Status: Active](https://www.repostatus.org/badges/latest/active.svg)](https://www.repostatus.org/#active)

**Documentation:** <https://grodansparadis.github.io/vscpl1drv-tinycan/>

A VSCP Level I ([CANAL](https://grodansparadis.github.io/vscp-doc-canal))
driver for the **Tiny-CAN** USB CAN interfaces from
[MHS Elektronik](https://www.mhs-elektronik.de). The VSCP daemon, VSCP Works,
vscp-cli, the VSCP simulator and any other CANAL host can use a Tiny-CAN
interface with it.

* Windows and Linux (also Raspberry Pi), where MHS supplies the Tiny-CAN
  library.
* Channels A and B of an interface, 10 kbit/s to 1 Mbit/s, standard and
  extended ids and remote frames.
* Listen only and no automatic retransmission, bus state (warning, passive,
  bus off) in the CANAL status, and a restart after bus off.
* The Tiny-CAN library (`mhstcan.dll`, `libmhstcan.so`) is loaded when the
  driver opens an interface: the driver builds without the Tiny-CAN SDK.
* The whole CANAL API (1.0.6) plus the CAN FD functions (1.1, classic
  frames only), with blocking calls, filter/mask, statistics and status.
  Made from [vscpl1drv-template](https://github.com/grodansparadis/vscpl1drv-template).

## Install the Tiny-CAN software

Install the Tiny-CAN software from
[MHS Elektronik](https://www.mhs-elektronik.de/index.php?module=content&action=show&page=downloads).
On Windows `mhstcan.dll` must be on the `PATH` (or give its path in the
configuration). On Linux `libmhstcan.so` must be where the system finds
libraries (`/usr/local/lib`, `LD_LIBRARY_PATH`) or given with its path.

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
sudo cmake --install build      # Linux: /var/lib/vscp/drivers/level1
```

Windows: `cmake -S . -B build -G "Visual Studio 17 2022" -A x64` and
`cmake --build build --config Release`. See [Build](docs/build.md). The
tests use a stand-in for the Tiny-CAN library; no interface is needed.

## Configuration

```
channel;bitrate;library;queue-size
```

All parts are optional: the channel `A` or `B` (default `A`), the bit rate
in kbit/s (10, 20, 50, 100, 125, 250, 500, 800 or 1000, default 125), the
path of the Tiny-CAN library (default `mhstcan.dll` / `libmhstcan.so`) and
the size of the receive queue (default 1000). Flags: bit 0 listen only,
bit 1 no automatic retransmission, bit 2 no restart after bus off. See
[Configuration and flags](docs/configure.md).

```bash
vscp-dump -i canal --driver build/vscpl1drv-tinycan.so --driver-config "A;125"
```

## Download

Click a badge above to see the successful runs and download a build from a
run page: `vscpl1drv-tinycan-linux-x86_64`, `-linux-arm64`, `-linux-armhf`,
`-windows-x64` and `-windows-x86`. Each has a `SHA256SUMS-<artifact>` file.

## Documentation

Read it at <https://grodansparadis.github.io/vscpl1drv-tinycan/>. The [docs](docs/README.md) folder (a docsify site): overview, configuration,
how the driver works, the CANAL API, building and testing. `man vscpl1drv-tinycan` after
installing.

## License

MIT, see [LICENSE](LICENSE). Changes are listed in
[README_CHANGES.md](README_CHANGES.md). Tiny-CAN is a trademark of MHS
Elektronik; this driver is not made by MHS Elektronik.

Copyright (C) 2000-2026 Ake Hedman, Grodans Paradis AB.

## Manual as PDF

The whole manual is available as a PDF:
[vscpl1drv-tinycan.pdf](https://github.com/grodansparadis/vscpl1drv-tinycan/releases/download/docs-latest/vscpl1drv-tinycan.pdf) (latest, made from the docs on master).
Every release includes the PDF manual of its own version, made by the
**PDF manual** workflow; see [docs/tools/README.md](docs/tools/README.md).
