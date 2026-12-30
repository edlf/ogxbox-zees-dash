#ifndef STORED_SETTINGS_H_
#define STORED_SETTINGS_H_

// The settings in the console's EEPROM that are numbers, through the kernel

// With the kernel's numbers for them
enum StoredSetting
{
    STORED_LANGUAGE = 7, // XC_LANGUAGE_ENGLISH and so on
    STORED_VIDEO = 8,
    STORED_AUDIO = 9,
    STORED_GAME_RATING = 10, // XC_PC_ESRB_ALL and so on
    STORED_PASSCODE = 11,    // Four buttons for the parental control, 0 is none
    STORED_MOVIE_RATING = 12,
    STORED_FLAGS = 17,
    STORED_DVD_REGION = 18, // 1 to 6, 0 if none was set yet
    STORED_VIDEO_STANDARD = 0x103
};

// Of STORED_FLAGS
const unsigned int FLAG_TURNS_OFF_WHEN_IDLE = 1;
const unsigned int FLAG_NO_DAYLIGHT_TIME = 2;

bool ReadStoredNumber(StoredSetting setting, unsigned int &value);
// 0 if it can't be read
unsigned int ReadStoredNumber(StoredSetting setting);
bool SaveStoredNumber(StoredSetting setting, unsigned int value);

#endif // STORED_SETTINGS_H_
