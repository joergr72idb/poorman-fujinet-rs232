# Junk in front of the answers

What went wrong between an IBM ThinkPad 390E and the self-built FujiNet, how it was found, and what helps. All on 2026-12-30.

## What it looked like

The driver loaded, showed the FujiNet's version and set the clock. But `DIR C:` was a matter of luck: parts of a listing, then errors.
The FujiNet's log showed a correct answer to every command, and the driver asking again and again. Only 4 of 20 disk blocks
were right at the first try.

A loose wire? A missing ground? Too fast? All plausible, all wrong.

## Measuring instead of guessing

`FNLINE` (in `tools/`) talks to the FujiNet without the driver and shows the raw bytes. The first run:

![First run: most answers are longer than they should be](images/fnline-first.jpg)

- 5 seconds of silence on the line: **0 stray bytes**. So no noise from outside.
- 123 of 140 answers "wrong", but look at how: `17 of 12 bytes`. Nothing is missing, there is **too much**, and the right answer
  (`C0 70 06 ...`) follows after the extra bytes.

The second run counted the two cases separately:

![Second run: junk in front, but no damage](images/fnline-second.jpg)

**112 of 135 answers had junk in front, 0 of 135 were damaged**, 75 disk blocks among them.

The junk comes while the PC sends its command, so it is taken to be a garbled echo of that command. Many of these bytes carry
the UART's framing error. Where in the ThinkPad or the module it arises is **not known**.

## Why the driver stumbled

FujiNet's packets are framed as in SLIP: `C0`, the contents, `C0`. A few bytes before the first `C0` should not matter. In
FUJINET.SYS (fujinet-rs232, revision 590bdb9) they did, for two reasons:

1. **A `C0` stayed behind.** An answer that fills the buffer exactly was finished before its closing `C0` had been read. The next call
   took that `C0` for the start of its own answer, and the junk after it for the contents.
2. **Too little patience.** The driver waits up to 15 seconds for the first byte, but only about 0.1 seconds for each one after that. A junk
   byte counted as the first. A disk block from the internet takes longer than 0.1 seconds, so the driver gave up too early.

## The fix

`driver/fujinet-sys-junk-before-reply.patch`:

- empties the receiver before each command,
- waits until the command's last bit is out, and drops what has come in until then,
- reads the closing `C0` of an answer that fills the buffer,
- keeps the long wait until the answer's first `C0`.

And in the firmware patch: the FujiNet now understands the driver's **resend command (05)** and sends its last answer again. The driver
already had that command, this firmware revision did not know it.

The changed driver shows itself as `590bdb9*`.

## Does it help?

| | requests | repeats |
|---|---|---|
| ThinkPad, 19200 baud, disk images and network | 1,440 | 0 |
| ThinkPad, 115200 baud, disk images and network | 968 | 0 |
| ThinkPad, 115200 baud, a match of Quest of the Four | 247,624 | 0 |

In an emulated PC (86Box), with a program in the line that puts junk in front of the answers:

| Driver | calls | repeats | wrong data |
|---|---|---|---|
| original, answers without delay | 120 | 64 | 0 |
| a first, incomplete version of this fix, answers 250 ms late | 120 | 88 | **39, without an error message** |
| the version in this repository, answers 250 ms late | 120 | 0 | 0 |

The middle row is why the fix has all four parts, and why it is worth testing with slow answers. The original driver was not
run with the 250 ms delay.

## Other things that cost time

- **The board restarted for ever** after the first flash. The PSRAM of an N16R8 is connected with eight lines (octal). Without a settings
  file of its own the build assumed four (quad). `firmware/build.sh` copies the right one.
- **`Serial port is 8250`, then nothing**: the ThinkPad's COM port was switched off in its setup.
- **The images are gone after a restart** of the FujiNet: mount them again on the web page.
- **Opening the board's USB port restarts it.** Keep one log window open instead of opening it again and again.
