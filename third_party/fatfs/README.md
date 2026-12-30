FatFs R0.15 (patch 1) by ChaN, <http://elm-chan.org/fsw/ff/>, under the license
in `LICENSE.txt`. It reads and writes the FAT32 and exFAT USB drives; the disk
functions it calls are in `src/system/usb_drives.cpp`.

Changed from the original:

- `ffconf.h`: exFAT, long names as UTF-8 (on the heap, which also makes it clear
  new folders in larger blocks), sectors up to 4096 bytes, 8 volumes, GPT disks,
  formatting, file locking and use from several threads.
- `ff.h`: includes `xtl.h` instead of `windows.h` on the Xbox.
