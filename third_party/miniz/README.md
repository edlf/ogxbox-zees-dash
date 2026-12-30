miniz 2.1.0 (`MZ_VERSION` 10.1.0) by Rich Geldreich, RAD Game Tools and Valve
Software, under the MIT license in `LICENSE.txt`. It reads zip files and packs new
ones, see `src/archive/zip_archive.cpp` and `zip_writer.cpp`.

Unchanged. It's built with `MINIZ_NO_STDIO`, `MINIZ_NO_TIME`,
`MINIZ_NO_ARCHIVE_WRITING_APIS` and `MINIZ_NO_ZLIB_COMPATIBLE_NAMES`: the last one
because D3DX has a zlib of its own.
