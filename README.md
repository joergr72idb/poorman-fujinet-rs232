# Poor man's FujiNet RS232

> **Made with AI:** most of this project was built together with Claude, Anthropic's AI assistant:
> much of the code, the documentation and the texts. The idea, the soldering iron and the testing on real
> machines are mine. If you'd rather not spend your time on AI-assisted work, that's completely
> fine - thanks for stopping by!

A serial [FujiNet](https://fujinet.online) from two ready-made boards and four wires: an ESP32-S3 board and an RS232 module.
It gives an old PC with DOS network drives and an internet connection over its COM port.

**This is not an official FujiNet project.** The firmware and the DOS driver are the FujiNet project's work; here are only a pin
map for this board, two small fixes, and what I learned on the way.

<img src="docs/images/self-built.jpg" width="40%" alt="The Freenove board and the MAX3232 module, joined by four wires"> <img src="docs/images/thinkpad.jpg" width="56%" alt="An IBM ThinkPad 390E plays Quest of the Four over it">

It ran for the first time on 2026-12-30, on an IBM ThinkPad 390E with FreeDOS. The same evening the ThinkPad played
[Quest of the Four](https://github.com/joergr72idb/quest-of-the-four) against an Atari 130XE, a C64 and a CPC 6128: more than
40 minutes at 115200 baud, 247,624 requests, not one repeat.

![Four real machines in one match](docs/images/match.jpg)

## Parts

- **Freenove ESP32-S3-WROOM (CAM) board, N16R8** (16 MB flash, 8 MB PSRAM). Or **another ESP32-S3 N16R8 board** (a DevKit, for example)
  wired as the official FujiNet RS232 S3 board: see [Other ESP32-S3 boards](#other-esp32-s3-boards). Any other pin map needs its own build.
- **MAX3232 module with a female DB9 socket** and four pins: VCC, GND, TXD, RXD. It must be a MAX**3**232 (3.3 V), not a MAX232 (5 V).
- Four jumper wires, a USB cable (it also powers the board).

## Wiring

![The four wires](docs/images/wiring.png)

| Freenove | MAX3232 module |
|---|---|
| 3V3 | VCC - **never 5 V**: the module would then put 5 V on the ESP32-S3's input |
| GND | GND |
| GPIO 42 | TXD |
| GPIO 47 | RXD |

Makers label TXD and RXD differently. If nothing arrives, swap these two wires. The socket goes straight onto the PC's serial port,
without a null modem cable. There is no handshake line. The board's microSD slot and LED keep their pins (SD card not tried).

### Other ESP32-S3 boards

`firmware/bin-s3/` uses the pin map of the official FujiNet RS232 S3 board (`rs232_s3.h`), with the same patch (resend, 19200 baud,
JSON fix):

| ESP32-S3 | |
|---|---|
| GPIO 42 | MAX3232 TXD |
| GPIO 41 | MAX3232 RXD |
| GPIO 21, 13, 11, 10 | SD card SCK, MISO, MOSI, CS |
| GPIO 14 | Wi-Fi LED, optional |

3V3 and GND as above. The map also names GPIO 4, 5, 6, 7, 15, 16 and 18 for handshake lines a four-pin MAX3232 module does not have;
keep them free. Unlike the official board, the safe-reset button (GPIO 39) and the SD card detect (GPIO 9) are switched off: on a bare
board these pins float and made the FujiNet reboot at random. The SD card is mounted at start; after changing it, restart the board.

Flash with `tools/flash.sh /dev/ttyACM0 s3`. Tested on an ESP32-S3 DevKit board, N16R8 (2027-01-01): Wi-Fi, web page, SD card and the
serial port work. Not yet with a DOS PC.

If an RGB LED on the board stays lit (blue, for example) after flashing, the program that was on it before left it on: unplug the
board once. This firmware does not use that LED.

## Install the firmware

On Linux or macOS with Python 3. Plug the cable into the board's USB socket marked UART or COM:

```sh
tools/flash.sh /dev/ttyACM0     # overwrites the firmware and the file system
tools/wifi.sh /dev/ttyACM0      # asks for the Wi-Fi name and password, 2.4 GHz only
```

`flash.sh` does not delete everything: the `nvs` and `update` areas and what lies behind the firmware stay, and old settings can still be
in there. To empty the whole board, before you give it away for example, run this after `flash.sh` has fetched esptool (not tried here):

```sh
build/venv-flash/bin/esptool.py --chip esp32s3 --port /dev/ttyACM0 erase_flash     # deletes everything, the firmware too
```

The password goes onto the board only. Your router then shows a new device; open its address in a browser for the FujiNet's web page:
mount disk images there and set the **Baud Rate** (19200 after flashing). Restart the board after changing it.
After a restart the images have to be mounted again.

The board logs at 460800 baud on the same USB socket. **The log can contain the Wi-Fi password** (the firmware writes it there when
the network is set from DOS): look through it before you post it anywhere. Opening that port restarts it.

`firmware/build.sh` builds the firmware from source, if you want to change something (`firmware/build.sh s3` for `bin-s3/`).

## On the PC

1. Switch the serial port on in the PC's setup. Without a port the driver says `Serial port is 8250` and hangs.
2. Write `disk/fujinet-dos.img` to a 1.44 MB floppy and boot from it (on Linux, `/dev/sdX` is the floppy drive, check it first:
   `sudo dd if=disk/fujinet-dos.img of=/dev/sdX bs=512 conv=fsync`).
3. In the boot menu choose the speed that is set on the web page: 1 = 115200, 2 = 19200.

4. `WIFI` lists the networks, asks for the password and connects the FujiNet (instead of `tools/wifi.sh`, or to change the network later).

The FujiNet's disk images are drives C: to J:. Or put the driver on your own disk, in `CONFIG.SYS`:

```
DEVICE=A:\FUJINET.SYS FUJI_PORT=1 FUJI_BPS=19200
```

![The driver starts](docs/images/driver.jpg)

## The problem with the driver

At first about half of all answers failed on the ThinkPad. Its serial port receives **a garbled echo of its own command**, one to some eight
bytes, in front of the FujiNet's answer. The line itself is clean. `driver/fujinet-sys-junk-before-reply.patch` makes FUJINET.SYS
skip these bytes. The whole story, with the measurements: **[docs/the-problem.md](docs/the-problem.md)**.

`tools/FNLINE.EXE` shows whether your PC does the same.

## JSON apps

DOS programs built with fujinet-lib 4.x (`weather.exe`, for example) switch the FujiNet's parser to JSON with the mode in the first
of two parameters. Firmware 488e9f329 reads only the second, gets "no parser" and answers every parse with an error. The patch carries
the upstream fix (fujinet-firmware #2591, 2026-12-05). Tested under DOS 6.22 on the DevKit board (2027-01-02).

A parse error can still come from the server: no connection, or an answer that is not JSON (an error page, for example). The FujiNet's
log on its USB socket shows which.

## Limitations

- **One PC, one board and one module on the serial port so far.** Reports from other machines are welcome.
- **Writing to the FujiNet's drives is not tested.** Don't try it with data you need.
- **`flash.sh` and `wifi.sh` are tested on Linux** (2026-12-31, on a second Freenove board): it starts, joins the Wi-Fi and shows its web
  page. That board has not been connected to a PC's serial port. `firmware/build.sh s3`, `flash.sh … s3` and `wifi.sh` are
  tested on macOS (2027-01-01) with a DevKit, see [Other ESP32-S3 boards](#other-esp32-s3-boards). `firmware/build.sh` for the
  Freenove has built `bin/` (2027-01-02); that build has not been flashed yet.
- **`WIFI` works on the ThinkPad** with the real board. Setting up a board that has never had a Wi-Fi network this way is not tested yet.
- **Why the echo happens is not known**, only what helps against it.
- No handshake: a PC with a slow processor or a UART without FIFO (8250, 16450) may lose bytes at 115200 baud. Use 19200 there.
- The changes are not part of the official FujiNet firmware or driver.

## What is in here

| Folder | |
|---|---|
| `firmware/` | the patch (against fujinet-firmware 488e9f329), the finished files in `bin/` (Freenove) and `bin-s3/`, `build.sh` |
| `driver/` | the patch (against fujinet-rs232 590bdb9), the finished `FUJINET.SYS`, `build.sh` |
| `tools/` | `flash.sh`, `wifi.sh`, and for DOS `WIFI.EXE` and the line test `FNLINE.EXE`, with their sources |
| `disk/` | the boot floppy, see [disk/README.md](disk/README.md) |
| `docs/` | the story of the problem, the pictures |

## License and thanks

GPL-3.0, like the [FujiNet firmware](https://github.com/FujiNetWIFI/fujinet-firmware) and
[fujinet-rs232](https://github.com/FujiNetWIFI/fujinet-rs232) that this is built on. A big thank you to the FujiNet project, to
[FreeDOS](https://www.freedos.org) and to [Open Watcom](https://github.com/open-watcom/open-watcom-v2).
