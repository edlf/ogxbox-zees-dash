# Zee's Dash

A dashboard for the original Xbox, built with RXDK. It has the look of
XBpartitioner and works mostly like UnleashX: it lists the games in your folders,
copies files and serves FTP.

## Installing

Copy the folder `build\Release\Build\ZeesDash` to the console, e.g. to
`E:\Apps\ZeesDash`, and start its `default.xbe` from your current dashboard.
Try it that way before making it the one the console boots.

The first start writes `Config.json`, with the settings and the menu, in that
folder. Copying a newer version over it leaves that file alone. UnleashX's
`Config.xml` isn't read.

## Controls

| Button | Home | File manager |
|---|---|---|
| A | open or start | open |
| B | back | up one folder |
| X | recently started | mark |
| Y | information | sort |
| Start | menu for the item | copy, move, rename, delete, zip, format, ... |
| LT / RT | hold while inserting a disc: don't open it | left / right pane |
| Black | stop or play the preview video | invert the marks |
| White | | the menu, like Start |
| Right stick click | the preview video in full screen, any button leaves it | one wide pane, or two |
| Back | back | leave |

Left and right move a page. The left stick works like the D-pad.

While the [music player](#music-player) plays, these work on every screen: a click of the left
stick pauses, the right stick pushed left or right changes the song, and up or down goes to the
next or previous folder or soundtrack. For videos and audio CDs they do the same with the
video or track.

A USB keyboard works too, plugged into a controller port with an adapter:

| Key | Button |
|---|---|
| Arrows | D-pad |
| Enter, A | A |
| Esc, Backspace, B | B |
| Space, X | X |
| Y | Y |
| F1, Menu | Start |
| Home, End | first and last item of a list or menu |
| Page Up, Page Down | a page up or down in a list or menu; the picture, 3D model or video before or after |
| L, R | LT, RT |
| I | Black |
| N | White |
| F | right stick click |
| Tab | Back |
| P, comma, period | pause the music, previous song, next song |
| < and > | previous and next folder or soundtrack |

The Xbox DVD remote works with its receiver in a controller port:

| Key | Button |
|---|---|
| Arrows, Select, Back | D-pad, A, B |
| Menu, Title | Start, Back |
| Display, Info | X, Y |
| Play or Pause, Stop, Skip | pause, stop, previous or next song, track or video |
| Reverse, Forward | White, Black: 10 seconds back or on in the players |
| 0 to 9 | digits in the on-screen keyboard; on the home screen the [shortcuts](#button-shortcuts) |

In the on-screen keyboard the triggers move the cursor in the text, and White goes round the
letters, capitals, symbols and accented letters.

Where it opens, a USB keyboard writes directly: the left and right arrows, Home and End move
the cursor, Delete deletes what is after it, Enter is OK and Esc
cancels. It also types in the text editor, where Enter starts a new line, F1 opens
the menu and Esc closes.

## Menu

The home screen starts with this menu, and [can be changed](#editing-the-menu):

- **Games** and **Applications**: the programs in the folders with those names
- **File manager**, **Launch DVD** and **Saved games**
- **Media**: music player, video player, soundtracks
- **System**: settings, system information, hard disk partitions, Xbox Live accounts
- **Power**: the Xbox dashboard, reboot, power cycle, shut down

## Drives

| Letters | |
|---|---|
| C, E, F, G, X, Y, Z | hard disk |
| D | DVD |
| H to O | memory units: controller 1 has H (top slot) and I, controller 2 J and K, ... |
| hdd1-C, hdd1-E, hdd1-F, hdd1-G, hdd1-X, hdd1-Y, hdd1-Z | second hard disk |
| usb0 to usb7 | USB drives with FAT32 or exFAT, in the order they were found |

Memory units and USB drives share the controllers' eight slots, in any mix. Over
FTP the drives are `/E`, `/H`, `/usb0`, `/hdd1-E`, and so on; in `Config.json` they
are `usb0:/` and `hdd1-E:/`.

A second hard disk takes the DVD drive's place on the cable and needs a BIOS that
supports it: Cerbios with `DriveSetup = 3` in `E:\Cerbios\cerbios.ini`. It has to be
formatted already. Games start from both disks, and the default menu lists the
`Games` and `Apps` folders of both; a `Config.json` from before this needs the
second disk's folders added to its `paths`.

The file manager and FTP work with all of them, and drives can come and go
while they are open. USB drives go in a controller's slot or, with an adapter,
straight into a controller port. The first FAT32, FAT16 or exFAT partition is
used, on MBR and GPT disks. They are as slow as the Xbox's USB 1.1: up to about
1 MB a second.

The Xbox's own drives take names of up to 42 plain characters (no accents, `+` or commas) and files of up to
4 GB; a copy with anything that doesn't fit is refused before it starts. FAT32 has the
same 4 GB limit, exFAT doesn't. Programs can't be started from memory units and
USB drives: copy them to the hard disk first.

The Xbox's font only has Western European characters. Others in names on USB drives, FTP
servers and in zip files show as codes, like `<65E5672C>.txt`. Such files can still be used, and
copies to other USB drives keep the real name.

Wait for a copy to finish before taking a drive out.

## File manager

Start shows what can be done with the marked items, or the selected one. Copying,
moving, zipping and unpacking go to the folder in the other pane. If there isn't
enough room for them they don't start; how large a zip gets is only known while it
is made.

- **One wide pane**: a click of the right stick, or `One wide pane` in the menu, gives the
  pane all the room, with room for the dates too. LT and RT still switch between the two.
- **Speed**: copying, moving, zipping, unpacking and FTP transfers show how fast they are and the time left.
- **When something fails**: copying, moving, deleting, zipping and unpacking ask whether to skip it and go on. If so,
  whatever else fails is skipped too, and a list at the end says what was. Skipped files stay where they are, also in a
  move. In a solid rar, files that need a damaged one before them are skipped with it. If the zip itself can't be written,
  zipping stops and nothing of it is left.
- **Replacing files**: the old file goes as soon as the new one is written. If you cancel or
  something fails, the one being replaced is gone.
- **Continuing a copy**: `Copy only what's missing there` leaves files that are
  already there with the same name and size, and copies the others again from their
  start. It doesn't compare what's in them.
- **Names the Xbox can't store**: copying, moving or unpacking to the hard disk or a memory
  unit stops before the first file if names are longer than 42 characters, or have accents,
  commas or `+`. It says how many there are; `Continue` changes them, like the FTP server does.
  Files whose names would become the same get different ones.
- **Sorting**: Y sorts a pane by name, size, type or date; the same one again turns
  the order around. It isn't kept after closing the file manager.
- **Properties**: adds up everything in a folder, or in all that is marked.
- **Zip, rar and xip**: A opens one like a folder, and copying from it unpacks. `Unpack
  into the other pane` unpacks all of it, `Zip into the other pane...` makes a zip.
  Rars from WinRAR 3 and later work, in several parts too: open the first. Not
  possible: archives with a password, changing an archive, making rars, and rars that need
  more memory than the console has free. The Microsoft dashboard's xips also have models, which
  aren't files of their own and aren't shown.
- **Pictures** (jpg, png, bmp, tga, dds, xbx, xpr): left and right show the next one
  in the folder, A zooms, X hides the text, Start is a slideshow. Large pictures
  are made smaller, and very large ones don't fit in the console's memory. An `.xpr` can
  have several, which come one after the other.
- **3D models** (xbg, and xm dumps of one mesh): the D-pad turns them, A zooms, LT and RT show the
  next one in the folder. Their textures aren't shown. `.xbg` files other than the Xbox SDK's
  don't open.
- **Songs and videos**: A plays them in the [music player](#music-player) or the
  [video player](#video-player), with the others in the folder.
- **Text**: A opens a text file up to 512 KB in the editor; `Open as text` does it for
  other files. A shows the keys, X deletes, Y starts a new line, Start has `Save`.
  Files on a disc only open to read.
- **Programs**: `Change the title...` changes the name of an `.xbe` shown in menus, up to
  40 characters.
- **Formatting**: in the list of drives, Start has `Format...`. It deletes everything on
  the drive. The hard disk's partitions become FATX; memory units and USB drives can be
  FATX (up to 4 GB), FAT32 or exFAT. C and the drive the dashboard runs from can't be
  formatted. Drives that aren't formatted are at the end of the list. The music stops
  and FTP users are disconnected before a drive is formatted.

## System information

`System`, `System information` has a page for each of these. LT and RT switch between
them, and what is on them is read again every three seconds.

- **Dashboard and temperatures**: version, memory, video mode, AV cable, temperatures, fan,
  controllers
- **Console**: version (1.0 to 1.6), serial number, when and where it was made, HDD key, MAC
  address, kernel, chips, regions, language and sound. Versions 1.2 and 1.3 can't be told
  apart, and neither can 1.4 and 1.5.
- **Hard disk**: model, serial number, firmware, size, type, if it's locked, Ultra DMA mode,
  IDE cable, and what it counts itself (SMART): health, temperature, hours, starts, bad
  sectors it replaced and sectors it can't read. A second hard disk has its own page.
- **Drives**: the space on each, and the DVD drive's model
- **Network**: addresses, cable and FTP server

**The HDD key unlocks this console's hard disk.** Write it down somewhere safe, and leave it
out of pictures you share.

What a drive doesn't tell is `not reported`. Hard disks can't be locked or unlocked here.

## Hard disk partitions

`System`, `Hard disk partitions` shows the partitions the BIOS uses: where each starts
and ends (in sectors, hexadecimal), its size, its FATX cluster size and a map of the disk.
LT and RT switch between two disks. Below it says if the disk has a partition table;
without one the BIOS has its own layout.

A formats the selected partition as FATX, which **deletes everything on it**, after
asking. C and the partition the dashboard runs from can't be formatted. The sizes can't
be changed here: use XBpartitioner for that.

A `Config.json` from before this doesn't have the entry. Once [editing is on](#editing-the-menu), add it with
`Edit the menu...`, `Add an entry...`, `Something the dashboard does...`, `Hard disk partitions`.

## Editing the menu

Turn on `Settings`, `Menu and games`, `Editing the menu` first: it's off by default. Then Start on the home screen has
`Edit the menu...`, for the open list and its selected entry:

- **Change it**: name, picture, preview video, password, and what it opens. For a list
  also its folders with games, if it's sorted, and if it runs everything in it.
- **Move it**: up and down move it, A is done, B puts it back. Sorted lists have no
  order of their own: turn `Sorted by name` off first.
- **Remove it**: files are never deleted. A list goes with everything in it.
- **Add an entry**, **Add a list**: a program, something the dashboard does, or an action
  you type.

Games found in a list's folders can be changed too: that adds an entry for them to
`Config.json`. Removing it brings back the game as it was found. Entries with a password
ask for it first. When the dashboard runs from a disc, changes last until it closes.

## Preview videos

A selected program's video plays next to the menu after half a second: the one chosen in
`Change it...`, or else `attractmode.xmv` or `preview.xmv` in the program's folder.
`Settings`, `Appearance`, `Preview videos` turns off the sound, or all of them.

They have to be `.xmv` files, up to 1280x720, on the hard disk or a disc. UnleashX's
`.wmv` previews don't play: the RXDK has no decoder for those. Videos on USB drives can't
be played, and incomplete files are skipped.

## Saved games

`Saved games` in the menu lists the titles with saves or downloads on the hard
disk; LT and RT switch to the memory units that are in. A on a save (or Start)
copies, moves or deletes it. Start on a title deletes everything it saved,
its downloads included. `Open its saved games` in a game's menu goes straight
there.

Sizes are in the Xbox's 16 KB blocks. Saves the game marks as not copyable
(`NoCopy`), and downloads, can only be deleted. A copy that fails or is
cancelled is removed again. The save it would have replaced stays, unless there
isn't room for both: then it's deleted first, and you're told before. Taking a
memory unit out during a copy leaves the unfinished save on it: delete that.

## Music player

`Media`, `Music player` plays `.mp3`, `.flac`, `.ogg`, `.oga`, `.opus`, `.wma` and `.wav`
files from any drive: the hard disk, memory units, USB drives and data discs. It starts in
the music folder, `E:\Music` until another is chosen.

| Button | |
|---|---|
| A | open a folder, or play a song and those after it |
| B | up one folder |
| X | pause |
| White / Black | 10 seconds back / forward |
| LT / RT | the song before / after |
| Start | play a folder and all in it, stop, shuffle, repeat, choose the music folder |
| Back | leave, the music goes on |

- The music goes on in the rest of the dashboard until something is started. It pauses for
  videos, soundtracks and audio CDs.
- `Settings`, `Sound`, `Music at the start` plays the music folder, or all soundtracks, when the
  dashboard starts.
- `folder.jpg`, `folder.png`, `cover.jpg` or `cover.png` in the song's folder is shown next to it.
- Songs that can't be played are skipped: damaged ones, and those with more than two channels.
- `.ogg` and `.oga` files can hold Vorbis or Opus, not FLAC or Speex.
- Letters other than those of Western European languages are shown as `?`.

## Video player

`Media`, `Video player` asks for a video and plays it on the whole screen, with sound. A
pauses, White and Black go about 10 seconds back and forward, X shows its name and time, B
closes. A video only goes on from pictures that are stored whole, so it can go a bit further.
Opened from the file manager, LT and RT show
the others in the folder.

Only `.xmv` videos play, up to 1280x720, and only from the hard disk or a disc in the
Xbox's format. The RXDK has no decoder for `.wmv` and other kinds. Videos on USB drives and
other data discs have to be copied to the hard disk first.

## Soundtracks

`Media`, `Soundtracks` has the soundtracks copied from audio CDs with the Xbox dashboard, where games look
for them too. A opens one and plays its songs one after another; LT and RT move
a song up and down. Start renames and deletes, and copies the songs marked with X, or a whole
soundtrack, to another one or a new one. White and Black go 10 seconds back and forward. Songs called `Track 3` get their new number. CDs can't be copied to soundtracks here,
only to [FLAC files](#copying-audio-cds).

## Xbox Live accounts

`System`, `Xbox Live accounts` copies the accounts on the hard disk to memory units and back, and deletes
them, in the Xbox's own format. The hard disk has room for eight accounts, a
memory unit for one. They are signed for the console: accounts written
here are found by games and the Xbox dashboard. New accounts can't be made.

## Settings

`System`, `Settings` in the menu:

- **Appearance**: theme, language (the console's own, or another one), text size, menu animations, preview videos,
  screen saver: the clock, a text, a video or a folder's pictures, with or without the music
- **Picture**: flicker filter, softening, screen position and size
- **Sound**: music that starts with the dashboard, the volume of music and videos, and of the menu sounds
- **Menu and games**: whether the menu can be changed, the last games are listed and games can be deleted, what a button
  held while the dashboard starts opens, and where pictures and videos of games come from
- **Discs**: which kinds of discs open when they're inserted, and with which program
- **Network**
  - **Address**: address, subnet mask, gateway and DNS servers, automatic or by hand
  - **FTP server**: on or off, user, password, port, changing names the Xbox can't store, letting other Xboxes find
    it, boost uploads
- **Console**: its name, the clock and its time server, Celsius or Fahrenheit, front light and its color for each kind
  of work, when the dashboard turns the console off, drives F and G
- **EEPROM**: [everything the console keeps in its EEPROM](#eeprom), with the TV, speaker and time zone settings

The console's name, the network settings, the clock and the EEPROM's settings are the console's own, so games and the Xbox
dashboard use them too. The others are in `Config.json`.

### Picture

Some TVs cut off the edges of the picture. `Settings`, `Picture`, `Screen position` moves it with the D-pad,
and shrinks it after X, down to 80%, until the whole frame can be seen. Text gets a little softer in a smaller
picture. It is full size unless you change it, and only the dashboard is moved and shrunk, not games.

If the picture can't be seen at all, hold Back on the controller while the dashboard starts:

- **Back**: a plain 640x480 picture with the default theme, without moving or shrinking the picture or
  preview videos, until a setting is changed or the dashboard starts again
- **Back and the right trigger**: also changes the console to NTSC
- **Back and the left trigger**: also changes the console to PAL

### Network

Settings made by hand start with the ones in use. The FTP server restarts
with a new address, so whoever is connected is dropped.

### EEPROM

- **Identity**: serial number, MAC address, hard disk key, online key, game region, see below
- **Region and language**: DVD region, the console's language, time zone, daylight saving time
- **TV**: standard, 480p, 720p, 1080i, normal, letterbox or widescreen picture, PAL 60 Hz
- **Speakers**: mono, stereo or Dolby Surround, Dolby Digital, DTS
- **Parental control**: the highest rating of games and of movies; removes the Xbox dashboard's passcode
- **Turn off in games when idle**: whether games turn the console off after hours without a button
- **Backup**: backs up the EEPROM, restores a backup, and resets the owner's settings: everything here but the identity
  and the TV standard becomes like in a new console. The Xbox dashboard asks for the language and the time again

The identity is what makes the console this one, so those five change together when the
settings close, after a question. The EEPROM is backed up first, what was written is read back, and the old one is
put back if it isn't right. The console uses the changes after a restart. Before you change them:

- A hard disk locked with the old **hard disk key** can't be used with the new one, so with a locked disk the
  console doesn't start any more. The dashboard says if one is locked, also before it restores a backup with another
  key, but it can't unlock it. Xbox Live accounts on the disk are signed with the key too: copy them to a
  memory unit first.
- Xbox Live and services like it know the console by its serial number and **online key**.

The hard disk key and the game region are encrypted with a key the kernel has. With a kernel that doesn't tell it
they can't be read, and stay as they are.

Backups are in the `EEPROM` folder beside the dashboard, or in `E:\ZeesDash\EEPROM` when it runs from a disc, 256 bytes each, like those other programs make. They
contain the console's keys, so don't pass them on. Only a backup the console would start with is restored:
one from an Xbox of another version isn't. What is after the settings, which version 1.6 uses for its memory, is left
alone.

#### TV

A change to the TV standard, the picture or the modes restarts the dashboard, which
then asks if the picture is right. Without an answer in 15 seconds the old settings
come back, so if the screen stays black just wait. The high definition modes need a
component cable and an NTSC console, and PAL 60 Hz needs a PAL one. 1080i is for games:
the dashboard itself doesn't use it.

The TV standard is in the part of the EEPROM the factory wrote, which the kernel doesn't
let programs change. The dashboard writes it there itself, checks it, and puts the old
one back if that fails. Make a backup first.

#### Speakers

The speakers, Dolby Digital and DTS are heard from the next start of a game or the
dashboard. Digital sound needs an optical output and a receiver. xemu closes when a
program starts with Dolby Surround or Dolby Digital, so don't turn them on there.

### Languages

Zee's Dash is in English, French, German and Spanish, all in the `.xbe`. By default it uses the console's language, or
English if that is another one.

The translations are in `src\core\translations_*.cpp`. What one of them lacks is shown in English.

### Pictures and videos from a server

With an address in `Settings`, `Menu and games`, `Pictures and videos from`, a game's menu (`Start`) has `Download its picture and video`.
The address is a folder with files named after the title ID that `Information` shows, such as `4D530004.png` and
`4D530004.xmv`. They become the game's `icon.png` and `preview.xmv`, and the ones it had are kept as
`.bak`. Any web server on your PC will do, for example `python -m http.server` in that folder.

UnleashX's own server, xbox-skins.net, isn't used: the games checked there in December 2026 only had
`.wmv` videos, which the dashboard can't play, and no pictures.

### Button shortcuts

Select a program in the menu, press Start and choose `Start with a button`. Hold that
button while the dashboard starts to open it. The digits of the DVD remote open theirs on the
home screen. `Settings`, `Menu and games`, `Button shortcuts`
shows and clears them. Programs with a password, or in a list with one, can't have a button.

### Turning off when idle

The console turns off when nobody has used it for the time chosen. Copies,
connected FTP users and music count as use.

A countdown shows for the last 60 seconds. Any button stops it, and so does a connecting FTP user.

## Discs

`Launch DVD` opens whatever is in the drive:

- **Games** start.
- **Audio CDs** show their tracks. A plays one and those after it, or stops. X copies them.
- **Data discs** open in the file manager, and over FTP as `/D`. They can only be read.
  CDs and DVDs can have the UDF format, any version up to 2.60, or ISO 9660, with Joliet for
  long names. UDF is used if a disc has both. If a disc was written in several sessions, files
  of the later ones can be missing.
- **Video DVDs** need a program that plays them: select it in the menu, press Start and
  choose `Open discs with it...`, or choose it in the settings. Audio CDs and data discs can
  open in another program too.

The drive has to be able to read the disc: many Xbox drives don't take CD-R.

`Start in NTSC or PAL...` in a game's menu starts it with that TV mode, whatever its
region. The EEPROM isn't changed for this: the old mode is back when the dashboard starts
again, or the console is turned off.

Inserted discs open by themselves if that is on in `Settings`, `Discs`. Each kind
has its own setting, all off at first.

### Copying audio CDs

X in an audio CD's list copies all tracks, or the selected one, to FLAC files: smaller than
on the CD, with the same sound. The name asked for, like `Artist - Album`, becomes
the folder in the music folder and the tags; the tracks are called `Track 01.flac` and so
on. The names of the songs aren't looked up. If there is less room than the tracks take on the CD,
it asks first.

A part that can't be read is tried a few times. If it still fails the copying stops and the
unfinished track is deleted; the finished ones stay, also after cancelling. The
tracks aren't read twice to compare them, so on a scratched disc listen to the result.

## Clock

`Settings`, `Console`, `Clock` has the date and time; the time zone and daylight saving
time are in `Settings`, `EEPROM`, `Region and language`. These are the console's own settings, so games and the Xbox dashboard use
them too. The summer time dates are today's; the Xbox dashboard's own list still
has the old American ones.

The clock is set by a time server (NTP) when the dashboard starts and the network
is up; if that fails it tries again every five minutes. The server is
`pool.ntp.org` unless you change it, to a name or an address. The server gives the time, not the zone: choose that once.

## Config.json

`Config.json` is in the dashboard's folder. If it has a mistake, a message says in
which line and the defaults are used. A setting that is missing has its default, and without `menu`
there is the default menu. After a mistake, saving settings then keeps the broken file as
`Config.bad`. If the file was edited since the dashboard started, in the text editor or over FTP,
settings aren't saved over it: restart the dashboard to use it. Names the dashboard doesn't know stay in the file. In paths, write
`/` or `\\`: a single `\` isn't valid in JSON.

| Setting | |
|---|---|
| `theme` | its name, as in the Theme menu |
| `language` | `automatic` for the console's, `English`, `French`, `German` or `Spanish` |
| `animations` | `true` or `false` |
| `previewVideos` | `sound`, `silent` or `off` |
| `screenSaverSeconds` | 0 for never |
| `screenSaver` | `shows`: `clock`, `text`, `video` or `pictures`; the `text`; the `video` file, from the hard disk; `pictures`: a folder; `music`: it goes on |
| `shutdownMinutes` | turns the console off when idle this long, 0 for never |
| `fahrenheit` | show temperatures in Fahrenheit |
| `led` | the front light: `automatic`, `green`, `orange`, `red` or `off` |
| `activityLed` | its color for `copying`, `busy` (other slow work), `ftpReceiving`, `ftpSending` and `screenSaver`; `normal` is the one of `led` |
| `textSize` | `normal` or `large` |
| `picture` | `flickerFilter`: 0 to 5, for interlaced TV modes; `soft`: softens the picture |
| `screenX`, `screenY` | moves the picture, -48 to 48 |
| `screenWidth`, `screenHeight` | shrinks the picture for TVs that cut off its edges, 80 to 100 percent |
| `driveF`, `driveG` | use these drives |
| `discs` | for `games`, `videos`, `audio` and `data`: `autoStart`: opened when they're inserted, `false` unless you change it; `program`: the `.xbe` that opens them, not for games |
| `menuOptions` | `delete`: games can be deleted in the menu; `edit`: the menu can be changed, normally `false`; `recent`: there is a list of the games that were started last; `mediaServer`: where [pictures and videos](#pictures-and-videos-from-a-server) come from |
| `shortcuts` | what each button held at the start opens, or a digit of the DVD remote (`Remote 1`): an action, as in the menu |
| `startupPassword`, `startupPasswordTries` | asked for at start; after too many wrong ones the console turns off |
| `music` | `folder`: where the music player starts and CDs are copied to; `shuffle`; `repeat`: `off`, `all` or `song`; `atStart`: `off`, `folder` or `soundtracks` |
| `volume` | in percent, 0 for none: `music`, for videos too, and `menu` |
| `clock` | `sync`, `server`, `port` |
| `ftp` | `enabled`, `user`, `password`, `port`, `autoRename`, `discoverable`, `boost`, `maxUsers`, `greeting`, `system` (what `SYST` answers), `firstPassivePort`, `lastPassivePort`. `maxUsers` is how many connections there can be at once, 1 to 15, normally 4; some programs open several. Nobody gets in without the user and the password |
| `servers` | the ones of the [FTP client](#ftp-client): `name`, `host`, `port`, `user`, `password`, `passive`, `remoteFolder` and `localFolder` to start in |
| `menu` | the entries, in order |

An entry with an `action` does something, one with `paths` or `items` is a list:

```json
{"text": "Halo", "action": "F:/Games/Halo/default.xbe", "icon": "E:/Icons/halo.png", "preview": "E:/Videos/halo.xmv"},
{"text": "Games", "paths": ["E:/Games", "F:/Games"], "password": "secret"},
{"text": "Tools", "sort": false, "items": [
  {"text": "Settings", "action": "Settings"},
  {"text": "Backup", "action": "Copy", "arg1": "E:/UDATA", "arg2": "F:/Backup"}
]}
```

`paths` are folders with games. Lists are sorted by name unless `sort` is `false`;
with `"batch": true` selecting one runs its items in order. `password`, `icon` and `preview`
work for both. `"tvMode"` starts a program in that mode: `NTSC M`, `NTSC J` or `PAL`. The actions have UnleashX's names:

- a path to an `.xbe`, `LaunchDVD`
- `FileManager`, `SavesManager` (or `GameManager`), `MusicPlayer`, `VideoPlayer`, `Soundtracks`, `LiveAccounts`, `Settings`, `Skins` (opens the themes), `SystemInfo`, `Partitions`, `SetClock`
- `Reboot`/`Restart`, `Reset`, `PowerCycle`, `Shutdown`, `TrayOpen`, `TrayClose`
- `FTPStart`, `FTPStop`, `FTPReset`, `FtpClient`
- `Copy`, `Move`, `Rename`, `Delete`, `Zip`, `Unzip` (or `UnRar`), `Format`
- `TextEditor`, `NetReset`, `VideoMode`, `PrepareHD`
- `AskUser`, `MessageBox`, `InputBox`
- `Xenium-OS`, `X2IGR_ON`, `X2IGR_OFF`, for those modchips

These need more than their name:

| Action | `arg1` | `arg2` |
|---|---|---|
| the path to an `.xbe` | what the program opens, like a ROM for an emulator, if it can take it | |
| `Copy`, `Move`, `Rename` | file or folder | where to |
| `Delete` | file or folder | |
| `Zip` | file or folder | the zip to make |
| `Unzip`, `UnRar` | the zip or rar, either works with both | folder to unpack into |
| `Format` | a whole drive: `F`, `usb0` | |
| `TextEditor` | the file; without it, a new one in `E:/` | |
| `VideoMode` | `NTSC M`, `NTSC J`, `PAL50` or `PAL60` | |
| `AskUser`, `MessageBox` | title | message, if there is no `text` |
| `InputBox` | title | text to start with, if there is no `text` |

Except for `Rename`, they replace files that are there without asking. `Format` always asks, also in a batch.
What was typed in an `InputBox` goes where a later item's `arg1` or `arg2` has
`$KBResult$`. If nothing was typed, such an item isn't run and the batch stops:

```json
{"text": "Back up the saves", "batch": true, "items": [
  {"action": "InputBox", "arg1": "Name of the backup", "arg2": "Saves"},
  {"action": "Zip", "arg1": "E:/UDATA", "arg2": "F:/$KBResult$.zip"}
]}
```

`PrepareHD` sets up a new hard disk, and **deletes everything on it**: C, E, X, Y and Z,
and F and G if you agree. It only works when the dashboard is started from a disc, and
asks twice. Then it copies what is in the disc's folder `CDrive` to C, `EDrive` to E, and so on for
F and G. If that leaves C without `evoxdash.xbe` or `xboxdash.xbe`, the dashboard
itself is copied there with that name. The disk has to be locked, or the BIOS has to take
unlocked ones: it doesn't do that.

### Different from UnleashX

- Settings are in `Config.json`; `Config.xml` is ignored.
- Two games with the same title are both listed.
- FTP `RMD` only removes empty folders, and `PORT` only connects back to the
  client itself.
- The network and TV settings are always the console's own.
- There are passwords, but no button passcodes.
- There are themes instead of skins.
- There is no `CopyDVD`.
- Hard disks can't be locked or unlocked.
- `VideoMode` restarts the dashboard and asks if the picture is right.
- `NetReset` doesn't turn on an FTP server that was off.
- The time server is asked with NTP only, not the older protocols.
- `MusicPlayer`, `VideoPlayer`, `Soundtracks`, `LiveAccounts` and `Partitions` are actions of its
  own. `arg1` can be a song or folder for `MusicPlayer`, and a video for `VideoPlayer`.
- Videos are `.xmv`, not `.wmv`.
- `SystemInfo` has no FTP statistics, flash chip or BIOS name.
- Deleting a game's saves leaves data its publisher shares between games.

## FTP

User and password are `xbox` unless changed. Besides the usual commands:
`SITE EXEC <xbe>`, `SITE REBOOT`, `SITE RESET`, `SITE SHUTDOWN`,
`SITE POWERCYCLE`, `SITE TRAYOPEN`, `SITE TRAYCLOSE`, `SITE FREESPACE <drive>`,
`SITE DRIVESTAT` (megabytes used, free and in total), `SITE MD5 <file>`,
`SITE XBERENAME "<xbe>" <new title>`, `SITE FTPRESET`, `SITE FTPSTOP` and `SITE NETRESET`.
`SITE TITLES <folder>` lists the games in a folder (path, title, bytes, bytes on the disk, title
ID, folders, files, region and ratings, with tabs between them) and puts their pictures in
`titleimage.zip` on the Z drive, or X or Y if Z is full; `SITE TITLEIMAGE` tells if it's there.
`SITE MAKE_FILE_TREE <folder>` lists every folder and file in `content.txt` on the same drive.
`HELP` lists them all.

Names the hard disk can't store (more than 42 characters, accents, commas and so on) are
changed: `Café, a long name that goes on and on and on.iso` becomes `Cafe_ a long name that goes on an~5434.iso`,
and the reply to the upload says so. The same name always becomes the same one. Turn it off
with `Settings`, `Network`, `FTP server`, `Change names the Xbox can't store`; they are refused then.

With `Settings`, `Network`, `FTP server`, `Other Xboxes can find it` the dashboard answers UnleashX and
Zee's Dash consoles that look for FTP servers. The answer has the FTP user and password in
it, so everybody on your network can read them; it's off unless you turn it on.

UnleashX and Avalaunch can upload whole folders over one connection ("boost"), which is
faster with many small files. That works here too, unless `Boost uploads` is off.

## FTP client

`Other FTP servers...` in the file manager's menu, or an entry with the action `FtpClient`.
It lists saved servers and the Xboxes that answer (see `Other Xboxes can find it` above;
theirs has to be on). X connects without saving, Start adds, changes and deletes servers.
Passwords are saved in `Config.json` as they are.

Once connected the console's files are on the left and the server's on the right. A opens a
folder, X marks, Start copies what is marked to the other side, whole folders too, and can delete, rename
and make folders. Y puts things in a queue instead, from as many folders as you want, to copy
later all at once. It asks before replacing files. What fails or
was cancelled stays in the queue; a folder in it is then copied again from its start. A file that
was cut off is deleted, on the server too, and so is the one it was replacing. If the downloads
don't fit, nothing starts and the queue stays. Names the
hard disk can't store are changed as in uploads. Copied files get the current date.

Folders go to other Xboxes with "boost" if they take it.

`Log` shows what both sides said. `Send a command` sends one of your own, and `Control the
other Xbox` opens its tray, restarts it or turns it off. If transfers don't start, change
`Passive mode`. There is no encryption (FTPS or SFTP).

In xemu downloads from a server on the PC often pause for 5 seconds: its network ignores the packet size
the Xbox asks for. Over a real network that shouldn't happen.

## Building

Needs Visual Studio 2022 (C++ workload) and the RXDK, with `RXDK_LIBS` pointing
to its `xbox` folder. Build `ZeesDash.sln`; the console folder and an ISO are
in `build\<configuration>`.

- `src/core`: no XDK headers, tested on the PC by `tests\run_tests.bat`
- `src/archive`: reading zip and rar, writing zip, tested on the PC too
- `src/system`: drives, files, launching, SMC
- `src/net`: network, FTP server and time client
- `third_party/fatfs`: FatFs by ChaN, for USB drives; its licence is there
- `third_party/miniz`: miniz, for zips; its licence is there
- `third_party/dr_libs`: dr_mp3, dr_flac and dr_wav, for songs; their licence is there
- `third_party/stb`: stb_vorbis, for Vorbis songs; its licence is at the file's end
- `third_party/opus`: the decoder of libopus, for Opus songs; its licence is there
- `src/ui`: renderer, menus and dialogs, from XBpartitioner
- `src/screens`, `src/app`: the screens and what ties them together
- `windows`: the Windows version, see below

Debug builds (`DASH_TEST_HOOKS`) also take `SITE PRESS <button>`,
`SITE SCREENSHOT <file.bmp>` and `SITE MEMORY`, to drive the dashboard from a script, e.g. in
xemu. Don't put a Debug build on a console others can reach.

[tests/emulator](tests/emulator/README.md) has checks that use this: they run the dashboard in xemu, copy, unpack and transfer
files, also stopping halfway, and look at the result.

The fonts are DejaVu, drawn by `tools\makefonts.bat`; their licence is in `fonts`.

### On Windows

`windows\build.bat` builds the dashboard as a Windows program and starts it, to try things
without a console. It needs Visual Studio 2022 but no RXDK. `windows\build.bat Debug` has the
`SITE` commands above.

It has the same code, on replacements for what the Xbox has (in `windows`). Its drives are folders in
`build\Windows\Drives`, and the dashboard never touches the PC's other files:

| | |
|---|---|
| `C`, `E`, `F`, `X`, `Y`, `Z` | the hard disk; the dashboard is in `E\Apps\ZeesDash` |
| `D` | the disc, if there is something in it |
| `H` to `O` | memory units: make the folder to plug one in |
| `H.img` to `O.img` | USB drives: an empty file of some MB can be formatted as FAT32 or exFAT |
| `EEPROM.bin` | the EEPROM, made the first time |
| `Console.ini` | what else an Xbox keeps outside its drives: network, name and clock |

Controllers work if Windows calls them Xbox ones (XInput), with LB as White and RB as Black, and the PC's keyboard is the
USB keyboard. Setting the clock doesn't change the PC's. Starting a game only says what an Xbox would
start. The FTP server is at 127.0.0.1, port 21, and only this PC reaches it.

These aren't there: `.xmv` and `.wma` files, `.tga` pictures, audio CDs, the partition
table, formatting hard disk partitions, Xbox Live accounts and the DVD remote. Memory is the PC's, so what fits here may
not fit on an Xbox. Speed and sound should be checked on a console too.

## Licence

Zee's Dash is under the MIT licence, see [LICENSE](LICENSE). That doesn't cover what others made:

| What | For | Licence |
|---|---|---|
| FatFs | USB drives | its own, BSD-style |
| miniz | zips | MIT |
| dr_mp3, dr_flac and dr_wav | songs | public domain or MIT No Attribution |
| stb_vorbis | Vorbis songs | public domain or MIT |
| libopus | Opus songs | BSD, 3 clauses |
| DejaVu | the fonts | Bitstream Vera's and Arev's |
| Microsoft's Xbox libraries | in every `.xbe`, but not in this repository | Microsoft's, not free software |

The builds have a `Licences` folder with the texts that have to come along. Keep it with the `default.xbe` when you
share a build.
