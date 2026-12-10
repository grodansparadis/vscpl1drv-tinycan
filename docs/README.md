# vscpl1drv-tinycan

A VSCP Level I driver, a *CANAL driver*, for the **Tiny-CAN** USB CAN
interfaces from [MHS Elektronik](https://www.mhs-elektronik.de). A CANAL
driver is a shared library (`.so` or `.dll`) with a small, fixed set of C
functions — the [CANAL API](https://grodansparadis.github.io/vscp-doc-canal)
— that hosts such as the VSCP daemon, VSCP Works, vscp-cli and the VSCP
simulator load at run time to talk to a CAN bus.

* Windows and Linux (also Raspberry Pi), where MHS supplies the Tiny-CAN
  library.
* Channels A and B, 10 kbit/s to 1 Mbit/s, standard and extended ids and
  remote frames.
* Listen only, no automatic retransmission, the bus state in the CANAL
  status and a restart after bus off.
* The Tiny-CAN library is loaded at run time: no Tiny-CAN SDK is needed to
  build the driver.
* All CANAL 1.0.6 functions plus the CAN FD functions of CANAL 1.1 (classic
  frames only; Tiny-CAN has no CAN FD here).
* Tested against a stand-in for the Tiny-CAN library, so the tests need no
  interface.

The driver was made from
[vscpl1drv-template](https://github.com/grodansparadis/vscpl1drv-template).

## Files

| File | What it is |
| :--- | :--------- |
| `src/canal-api.cpp` | The exported CANAL functions. They look up the driver object for a handle and call it. |
| `src/tinycan-driver.h/.cpp` | The driver object. The `HARDWARE` section at the end uses the Tiny-CAN library. |
| `src/tinycan-lib.h/.cpp` | The parts of the Tiny-CAN API the driver uses, loaded at run time. |
| `src/dynlib.h/.cpp` | Loads a shared library at run time (dlopen / LoadLibrary). |
| `src/driverinfo.h` | The XML returned by `CanalGetDriverInfo`. |
| `src/version.h` | The driver version (year.month.patch), also returned by `CanalGetDllVersion`. |
| `src/vscpl1drv-tinycan.def` | The export list of the Windows DLL. |
| `tests/test-driver.cpp` | Loads the built driver and tests the CANAL API. |
| `tests/fake-mhstcan.cpp` | A stand-in for the Tiny-CAN library with channels A and B wired together. |
| `cmake/dependencies.cmake` | Fetches the VSCP sources (for `canal.h`). |
| `man/vscpl1drv-tinycan.1.md` | The man page, converted with pandoc. |

## License

MIT. See the [LICENSE](https://github.com/grodansparadis/vscpl1drv-tinycan/blob/master/LICENSE) file.
Tiny-CAN is a trademark of MHS Elektronik; this driver is not made by MHS
Elektronik.
