# Test and use

## The tests

```bash
ctest --test-dir build --output-on-failure
```

| Test | What it checks |
| :--- | :------------- |
| `driver` | `tests/test-driver.cpp` loads the built library with `dlopen` (`LoadLibrary` on Windows), finds every CANAL function by name and checks them against `fake-mhstcan`, a stand-in for the Tiny-CAN library whose channels A and B are wired together: versions, driver information, invalid configurations, a library that can not be loaded, frames both ways, standard, extended and remote frames, no CAN FD, 300 frames in order, messages that are not frames, filter/mask, bit rates, bus state and the restart after bus off, the flags, closing while another thread waits, and that the library is started once and stopped after the last close. |
| `update_version` | The version updater used by the *Update version* workflow. |

## Try it with vscp-cli

```bash
vscp-dump -i canal --driver build/vscpl1drv-tinycan.so --driver-config "A;125"
```

## Use it in the VSCP daemon

In `/etc/vscp/vscpd.json`:

```json
"drivers": {
  "level1": [
    {
      "enable": true,
      "name": "tinycan",
      "config": "A;125",
      "flags": 0,
      "translation": 0,
      "path": "/var/lib/vscp/drivers/level1/vscpl1drv-tinycan.so",
      "guid": "FF:FF:FF:FF:FF:FF:FF:F5:00:00:00:00:00:00:00:00"
    }
  ]
}
```

## Use it in VSCP Works

* As a VSCP connection: add a *CANAL* connection with this driver.
* As a raw CAN bus: add a *Raw CAN* connection with this driver as a CANAL
  driver. (On Windows the Qt CAN bus plugin `tinycan` works too.)
