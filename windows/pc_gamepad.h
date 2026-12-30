#ifndef PC_GAMEPAD_H_
#define PC_GAMEPAD_H_

// Windows' own XInput, apart from the Xbox's functions with the same names

struct PcGamepad
{
    unsigned long packet;
    unsigned short buttons; // XINPUT_GAMEPAD_A and so on, Windows' ones
    unsigned char left_trigger;
    unsigned char right_trigger;
    short left_x;
    short left_y;
    short right_x;
    short right_y;
};

const unsigned short PC_BUTTON_DPAD_AND_MENU = 0x00FF; // The same bits on the Xbox
const unsigned short PC_BUTTON_LEFT_SHOULDER = 0x0100;
const unsigned short PC_BUTTON_RIGHT_SHOULDER = 0x0200;
const unsigned short PC_BUTTON_A = 0x1000;
const unsigned short PC_BUTTON_B = 0x2000;
const unsigned short PC_BUTTON_X = 0x4000;
const unsigned short PC_BUTTON_Y = 0x8000;

// False if there is none in that place, 0 to 3
bool ReadPcGamepad(int place, PcGamepad &pad);

#endif // PC_GAMEPAD_H_
