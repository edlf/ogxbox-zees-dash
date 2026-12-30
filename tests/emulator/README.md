# Emulator checks

They start the dashboard in xemu, press buttons and look at the files afterwards: on the hard disk, on USB drives and
memory units, and on FTP and web servers that the checks run on this PC. What needs no Xbox is tested by
`tests\run_tests.bat` instead, which is much faster.

## Setting up

- Python 3.9 or newer; nothing else to install
- The RXDK, and a Debug build of `ZeesDash.sln`: only those take button presses over FTP
- [xemu](https://xemu.app) and `qemu-img`, which comes with QEMU
- The files xemu needs: an Xbox boot ROM, a BIOS that starts unsigned programs, and a formatted hard disk. They aren't here.

Copy `settings.example.json` to `settings.json` and fill in where they are. Git ignores that file. With `"video"` and the
path of an `.xmv` in it, playing videos is checked too; without one that check is skipped.

The checks never write to your hard disk image or EEPROM: each one starts with its own copy. Your own xemu can stay open, but
don't change its hard disk while they run.

## Running

    python tests\emulator\run.py                  all of them, two at a time
    python tests\emulator\run.py --at-once 3      three at a time, if the PC can take it
    python tests\emulator\run.py ftp_browser      only those with this in their name

Each takes about a minute. xemu's windows open minimized; leave them like that.

`build\emulator` has a folder for each check with pictures of the screen, the last one from when it ended. Look there first
when one fails.

## Adding one

`test_memory.py` uses things again and again and fails when the free memory keeps going down.

Derive from `ConsoleTest` and give `start` the menu entries the check needs, so there is little to press. Check the
result in the files: the pictures are only there for people. Wait for a file with `wait_for_name` or `wait_for_content`
rather than for a time. To stop something halfway use `stop_work`, with files that take about three seconds.

Not checked here: how the screens look, sound, video, audio CDs, and what only a real Xbox has, such as its temperatures.
