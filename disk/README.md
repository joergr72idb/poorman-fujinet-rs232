# The boot floppy

`fujinet-dos-quest.img`: 1.44 MB, FreeDOS 1.4 with the changed FUJINET.SYS and FujiNet's DOS tools.

| Command | |
|---|---|
| `QUEST address [port]` | [Quest of the Four](https://github.com/joergr72idb/quest-of-the-four), a network game for four. Run its server on another computer and give its address |
| `BUGS` | [Solder Bugs](https://github.com/joergr72idb/solder-bugs), a small game without network |
| `FNLINE [COM] [baud]` | the line test; choose 3 (without FujiNet) in the boot menu first |
| `FCONFIG` | the FujiNet's network settings |
| `FMOUNT`, `NCOPY`, `NGET`, `NPUT` | FujiNet's own tools |

## Sources

- FreeDOS: https://www.freedos.org (GPL-2.0 or later; each part has its own license)
- FUJINET.SYS: `../driver/`. The tools: fujinet-rs232 590bdb9, unchanged
- FNLINE: `../tools/fnline.c`
- Solder Bugs: its repository, unchanged (MIT)
- QUEST.EXE: `clients/dos` in the Quest repository with the two files in `quest-client/`, so that the server's address is given on the command
  line instead of being compiled in. In `clients/dos`, with Open Watcom and fujinet-lib for MS-DOS (`$FNLIB`):

```sh
F="-q -0 -bt=dos -ms -ox -s -I$FNLIB/include -I$FNLIB -I. -I../common -DPLAYER_NAME=\"IBMPC\""
wcc $F -Dmain=quest_main -fi=questarg.h -fo=build/quest_core.obj ../common/quest_core.c
wcc $F -fo=build/platform.obj platform.c
wcc $F -fo=build/questarg.obj questarg.c
wlink OPTION quiet SYSTEM dos NAME build/QUEST.EXE \
  FILE build/quest_core.obj,build/platform.obj,build/questarg.obj LIBRARY $FNLIB/libfujinet.msdos.a
```
