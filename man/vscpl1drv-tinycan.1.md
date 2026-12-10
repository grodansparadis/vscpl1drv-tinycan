% VSCPL1DRV-TINYCAN(1) VSCP Level I driver
% Åke Hedman, Grodans Paradis AB
% December 2026

# NAME

vscpl1drv-tinycan - VSCP Level I (CANAL) driver for Tiny-CAN interfaces

# SYNOPSIS

**vscpl1drv-tinycan.so** (Linux), **vscpl1drv-tinycan.dll** (Windows)

A CANAL driver. It is loaded by the VSCP daemon (**vscpd**(8)), VSCP Works,
**vscp-cli**, the VSCP simulator or any other program that uses the CANAL
API. The host passes a configuration string and flags to **CanalOpen**.

# DESCRIPTION

**vscpl1drv-tinycan** connects a CANAL host to a Tiny-CAN USB CAN interface from MHS
Elektronik. It uses the Tiny-CAN library (*mhstcan.dll* on Windows,
*libmhstcan.so* on Linux), which is loaded when an interface is opened and
must be installed with the Tiny-CAN software.

Channels A and B, 10 kbit/s to 1 Mbit/s, standard and extended ids and
remote frames are supported. Several channels can be open at the same time.

# CONFIGURATION STRING

The configuration string is a semicolon separated list. All parts are
optional.

    channel;bitrate;library;queue-size

*channel*
:   *A* (default) or *B*. Also *0*, *1*, *can0.0* or *can0.1*.

*bitrate*
:   Bit rate in kbit/s: 10, 20, 50, 100, 125 (default), 250, 500, 800 or
    1000. Also accepted in bit/s.

*library*
:   Path of the Tiny-CAN library. Default *mhstcan.dll* or *libmhstcan.so*,
    searched for the way the system does.

*queue-size*
:   Size of the receive queue in frames, 1 to 1000000, default 1000.

An invalid configuration string, a library that can not be loaded or an
interface that is not connected makes **CanalOpen** fail.

# FLAGS

Bit 0 (1)
:   Listen only. The interface never sends.

Bit 1 (2)
:   No automatic retransmission.

Bit 2 (4)
:   Do not restart the CAN controller after bus off.

# STATUS

**CanalGetStatus** reports the bus state: active, warning, passive, bus off,
or stopped when the interface is unplugged.

# FILTER AND MASK

**CanalSetFilter** and **CanalSetMask** select the received frames by id. A
frame is received when ((id XOR filter) AND mask) is zero. The default mask
0 receives everything.

# EXAMPLES

Configuration of the driver in the VSCP daemon (*/etc/vscp/vscpd.json*):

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

Watch the bus with **vscp-dump**(1):

    vscp-dump -i canal --driver /var/lib/vscp/drivers/level1/vscpl1drv-tinycan.so \
              --driver-config "A;125"

# FILES

*/var/lib/vscp/drivers/level1/vscpl1drv-tinycan.so*
:   The driver (Linux).

# SEE ALSO

**vscpd**(8), **vscp-dump**(1), **vscp-send**(1), **vscpsim**(1)

The CANAL API: <https://grodansparadis.github.io/vscp-doc-canal>

Tiny-CAN: <https://www.mhs-elektronik.de>

The source code and the documentation:
<https://github.com/grodansparadis/vscpl1drv-tinycan>

# COPYRIGHT

Copyright 2000-2026 Åke Hedman, Grodans Paradis AB. MIT license.
