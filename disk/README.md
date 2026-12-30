# The boot floppy

`fujinet-dos.img`: 1.44 MB, FreeDOS 1.4 with the changed FUJINET.SYS and FujiNet's DOS tools.

| Command | |
|---|---|
| `WIFI` | choose the FujiNet's Wi-Fi network; `WIFI /S` only lists them |
| `FCONFIG` | the FujiNet's network settings |
| `FMOUNT`, `NCOPY`, `NGET`, `NPUT` | FujiNet's own tools |
| `FNLINE [COM] [baud]` | the line test; choose 3 (without FujiNet) in the boot menu first |

`WIFI` does the job of FujiNet's own `SETSSID`, which does not work at revision 590bdb9: it sends the size of a pointer instead of
the size of the data and leaves out the number of parameters, so the firmware refuses it.

DOS has the US keyboard layout here. On other keyboards many signs of a password are on other keys, so `WIFI` can show the password
while you type it.

## Sources

- FreeDOS: https://www.freedos.org (GPL-2.0 or later; each part has its own license)
- FUJINET.SYS: `../driver/`. FujiNet's tools: fujinet-rs232 590bdb9, unchanged
- WIFI and FNLINE: `../tools/wifi.c`, `../tools/fnline.c`
