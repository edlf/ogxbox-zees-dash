#ifndef XDEVICE_REMOTE_H_
#define XDEVICE_REMOTE_H_

#include <xtl.h>

// RXDK's xapilib has it, but its headers don't
extern "C" XPP_DEVICE_TYPE XDEVICE_TYPE_IR_REMOTE_TABLE;
#define XDEVICE_TYPE_IR_REMOTE (&XDEVICE_TYPE_IR_REMOTE_TABLE)

#endif // XDEVICE_REMOTE_H_
