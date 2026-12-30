# Spec: what's left to do

**Decided:** when a file is replaced, the old one may go first. If you cancel or something fails, it's gone; that's up
to the user. So no temporary names, no renaming at the end and nothing extra from FTP servers. This goes for the file
manager, FTP both ways, "boost" uploads and audio CD copies.

What was open because of that is dropped: keeping the server's old file, keeping the other Xbox's old file,
the warning about room for both files, and leftover `~copying.tmp` files.

## Decisions for you

| # | Question | My suggestion |
|---|---|---|
| A | Saved games still keep the old save until the new one is whole, and warn if there's no room for both. Simplify that too? | Keep it: a lost save can't be copied again |
| B | The FTP queue has uploads and downloads, and the downloads don't fit. Hold back everything, or start the uploads? | Hold back everything, as now |

## Still to try

Copying, moving, zipping and unpacking are only tested in the emulator: they use the Xbox's own file functions, which
the PC tests don't have. The sums for the room do have PC tests.

**Not tried by me, needs real things:**
- A real Xbox, for skipping what fails, stopping halfway, moving within a drive, the screen position and size, and the
  keyboard's Home, End, Page Up and Page Down
- A real memory unit
- A real audio CD
- FTP servers other than this dashboard's and a small test server of mine
- Solid RAR files, which only have PC tests
- Discs burned on a PC, and UDF 2.60

## Stays as it is

- **How large a zip gets** can't be known beforehand. A full drive ends it with an error.
- **USB drives that don't tell how much is free:** a full drive ends the copy with an error.
- **Not possible:** `.wmv` videos (no decoder in the RXDK) and `https://`.
- **Left out on purpose:** skins, button passcodes, `CopyDVD`, hard disk locking and XML settings.
