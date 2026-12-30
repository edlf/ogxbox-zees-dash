#ifndef MUSIC_CONTROL_H_
#define MUSIC_CONTROL_H_

// What the right stick and the left stick's click do on every screen
enum MusicControl
{
    MUSIC_CONTROL_NONE,
    MUSIC_CONTROL_PAUSE,
    MUSIC_CONTROL_STOP, // Only on the DVD remote
    MUSIC_CONTROL_NEXT_SONG,
    MUSIC_CONTROL_PREVIOUS_SONG,
    MUSIC_CONTROL_NEXT_FOLDER,
    MUSIC_CONTROL_PREVIOUS_FOLDER
};

#endif // MUSIC_CONTROL_H_
