# Configuration and flags

A host opens a CANAL driver with two values: a **configuration string** and
**flags**. Both are passed to `CanalOpen(const char *pDevice, unsigned long
flags)`. In the VSCP daemon they are `config` and `flags` in the driver's
entry, in vscp-cli `--driver-config` and `--flags`.

## Configuration string

A semicolon separated list. All parts are optional; numbers are decimal or
hex with `0x`.

```
channel;bitrate;library;queue-size
```

| Part | Range | Default | Description |
| :--- | :---- | :------ | :---------- |
| `channel` | `A`, `B` (or `0`, `1`, `can0.0`, `can0.1`) | `A` | The channel of the interface. Interfaces with one channel have only A. |
| `bitrate` | 10, 20, 50, 100, 125, 250, 500, 800, 1000 | 125 | Bit rate in kbit/s. Also accepted in bit/s (125000). |
| `library` | path | `mhstcan.dll` (Windows), `libmhstcan.so` (Linux) | The Tiny-CAN library. Without a folder it is searched for the way the system does. |
| `queue-size` | 1-1000000 | 1000 | Frames the receive queue holds. Frames that arrive when it is full are counted as overruns. |

Examples:

| String | Means |
| :----- | :---- |
| *(empty)* | Channel A at 125 kbit/s |
| `B;500` | Channel B at 500 kbit/s |
| `A;250;C:\Program Files\Tiny-CAN\API\mhstcan.dll` | The library from a folder that is not on the `PATH` |
| `A;125;/opt/tiny_can/libmhstcan.so` | The same on Linux |
| `A;1000;;10000` | 1 Mbit/s and a receive queue of 10000 frames |

An invalid string, a library that can not be loaded, or an interface that is
not connected makes `CanalOpen` fail and return 0.

`CanalSetBaudrate` changes the bit rate of an open interface. It takes kbit/s,
bit/s or the `CANAL_BAUD_...` codes of `canal.h`.

## Flags

| Bit | Value | Description |
| :-: | :---: | :---------- |
| 0 | 1 | Listen only: the interface never sends, not even acknowledges. `CanalSend` returns `CANAL_ERROR_NOT_SUPPORTED`. |
| 1 | 2 | No automatic retransmission of frames that were not acknowledged or lost arbitration. |
| 2 | 4 | Do not restart the CAN controller after bus off. Without it the driver restarts it, as Qt's Tiny-CAN plugin does. |

## Bus state

The driver asks the library for the bus state four times a second.
`CanalGetStatus` reports it in `channel_status` (`CANAL_STATUS_ACTIVE`,
`..._BUS_WARN`, `..._PASSIVE`, `..._BUS_OFF`, `..._STOPPED` when the
interface is unplugged). `CanalGetStatistics` counts the times the bus
reached the warning level (`cntBusWarnings`) and bus off (`cntBusOff`).

## Filter and mask

`CanalSetFilter` and `CanalSetMask` select the received frames by id. A frame
is received when

```
((id XOR filter) AND mask) == 0
```

that is, the bits that are one in the mask must be equal in the id and the
filter. The default mask 0 receives everything. The filter is applied in the
driver, not in the interface.

## Driver information

`CanalGetDriverInfo` returns an XML description of the configuration string
and the flags (`src/driverinfo.h`). VSCP Works uses it to show a dialog for
them.
