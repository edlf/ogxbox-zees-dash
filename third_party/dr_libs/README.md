dr_mp3 0.7.5, dr_flac 0.13.5 and dr_wav by David Reid,
<https://github.com/mackron/dr_libs>, in the public domain or under the MIT No
Attribution license, see `LICENSE.txt`. They decode songs, see
`src/system/song_files.cpp`.

The three are unchanged. `dr_libs.h` and `dr_libs.c` are the dashboard's own: they
build them without SSE2, which the Xbox doesn't have, and without file access.
