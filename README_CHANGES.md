# Changes in vscpl1drv-tinycan

## Unreleased

- Docs: link to the documentation at the top of the README
- vscp library b77097bc: VSCP event dates read from JSON and XML were one month late, and the legacy JSON key `vscpObId` is read
- First version: a CANAL driver for Tiny-CAN interfaces (channels A and B,
  10 kbit/s - 1 Mbit/s, listen only, bus state, restart after bus off), with
  the Tiny-CAN library loaded at run time. Made from vscpl1drv-template.
