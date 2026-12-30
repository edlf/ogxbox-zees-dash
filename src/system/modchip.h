#ifndef MODCHIP_H_
#define MODCHIP_H_

// What some modchips can be told. All of it counts from the next reset.

// A Xenium starts its own menu. Does nothing on a console without one.
void ChooseXeniumOs();

// The X2's reset with the controller, in games. It's off while a file is on E.
bool IsX2IgrOn();
// False with GetLastError()'s code
bool SetX2Igr(bool on);

#endif // MODCHIP_H_
