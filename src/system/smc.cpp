#include "smc.h"
#include "kernel.h"

static const UCHAR SMC_ADDRESS = 0x20;

enum SmcCommand
{
    SMC_POWER = 0x02,
    SMC_LED_OVERRIDE = 0x07,
    SMC_LED_PATTERN = 0x08,
    SMC_CPU_TEMPERATURE = 0x09,
    SMC_BOARD_TEMPERATURE = 0x0A,
    SMC_TRAY = 0x0C,
    SMC_FAN_SPEED = 0x10,
    SMC_RESET_ON_EJECT = 0x19 // 0: on, 1: off
};

static const ULONG POWER_RESET = 0x01;
static const ULONG POWER_CYCLE = 0x40;
static const ULONG POWER_OFF = 0x80;

static const int FAN_STEPS = 50; // The SMC counts in 2% steps

static ULONG read_smc(SmcCommand command)
{
    ULONG value = 0;
    if (HalReadSMBusValue(SMC_ADDRESS, (UCHAR)command, FALSE, &value) < 0)
    {
        return 0;
    }
    return value & 0xFF;
}

static void write_smc(SmcCommand command, ULONG value)
{
    HalWriteSMBusValue(SMC_ADDRESS, (UCHAR)command, FALSE, value);
}

static void write_power(ULONG value)
{
    write_smc(SMC_POWER, value);
    Sleep(INFINITE);
}

int ReadCpuTemperature()
{
    return (int)read_smc(SMC_CPU_TEMPERATURE);
}

int ReadBoardTemperature()
{
    return (int)read_smc(SMC_BOARD_TEMPERATURE);
}

int ReadFanPercent()
{
    return (int)read_smc(SMC_FAN_SPEED) * 100 / FAN_STEPS;
}

// Four steps that repeat: red in the upper half, green in the lower
static ULONG led_pattern(LedColor color)
{
    switch (color)
    {
    case LED_GREEN:
        return 0x0F;
    case LED_ORANGE:
        return 0xFF;
    case LED_RED:
        return 0xF0;
    default:
        return 0x00;
    }
}

void SetLed(LedColor color)
{
    if (color == LED_AUTOMATIC)
    {
        write_smc(SMC_LED_OVERRIDE, 0);
        return;
    }
    write_smc(SMC_LED_PATTERN, led_pattern(color));
    write_smc(SMC_LED_OVERRIDE, 1);
}

TrayState ReadTrayState()
{
    ULONG state = 0;
    ULONG changes = 0;
    if (HalReadSMCTrayState(&state, &changes) < 0)
    {
        return TRAY_BUSY;
    }
    switch (state & 0x70)
    {
    case 0x10:
        return TRAY_OPEN;
    case 0x40:
        return TRAY_EMPTY;
    case 0x60:
        return TRAY_HAS_DISC;
    default:
        return TRAY_BUSY;
    }
}

void KeepRunningOnEject()
{
    write_smc(SMC_RESET_ON_EJECT, 1);
}

void OpenTray()
{
    KeepRunningOnEject();
    write_smc(SMC_TRAY, 0);
}

void CloseTray()
{
    write_smc(SMC_TRAY, 1);
}

void RebootConsole()
{
    write_power(POWER_RESET);
}

void PowerCycleConsole()
{
    write_power(POWER_CYCLE);
}

void ShutDownConsole()
{
    HalInitiateShutdown();
    write_power(POWER_OFF);
}
