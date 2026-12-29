# Changes in vscpl1drv-tinycan

## v26.12.9 - 2026-12-29

- Packages: a Debian package for amd64, arm64 and armhf (Raspberry Pi), built in Debian bookworm, also in the VSCP apt repository, https://apt.vscp.org
- CI: a version tag makes the release, with the changes, all packages and their checksums, and the PDF manual (`.github/workflows/release.yml`; run by hand it is a dry run)
- Docs: link to the documentation at the top of the README
- vscp library b77097bc: VSCP event dates read from JSON and XML were one month late, and the legacy JSON key `vscpObId` is read
- First version: a CANAL driver for Tiny-CAN interfaces (channels A and B,
  10 kbit/s - 1 Mbit/s, listen only, bus state, restart after bus off), with
  the Tiny-CAN library loaded at run time. Made from vscpl1drv-template.
