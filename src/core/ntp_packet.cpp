#include "ntp_packet.h"
#include <string.h>

// The first byte: leap warning (2 bits), version (3), mode (3)
static const int NTP_VERSION = 4;
static const int MODE_CLIENT = 3;
static const int MODE_SERVER = 4;
static const int LEAP_NOT_SYNCHRONIZED = 3;
static const int STRATUM_MAX = 15;

static const int STRATUM_OFFSET = 1;
static const int ORIGINATE_OFFSET = 24; // The request's transmit time
static const int TRANSMIT_OFFSET = 40;

static const unsigned long long SECONDS_1601_TO_1900 = 9435484800ULL;
static const unsigned long long TICKS_PER_SECOND = 10000000ULL;

static unsigned long long read_big_endian(const unsigned char *data)
{
    return ((unsigned long long)data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3];
}

void MakeNtpRequest(const unsigned char (&cookie)[NTP_COOKIE_SIZE], unsigned char (&packet)[NTP_PACKET_SIZE])
{
    memset(packet, 0, sizeof(packet));
    packet[0] = (unsigned char)((NTP_VERSION << 3) | MODE_CLIENT);
    memcpy(packet + TRANSMIT_OFFSET, cookie, sizeof(cookie));
}

bool ReadNtpReply(const unsigned char *data, int size, const unsigned char (&cookie)[NTP_COOKIE_SIZE], unsigned long long &time)
{
    if (size < NTP_PACKET_SIZE || (data[0] & 7) != MODE_SERVER || (data[0] >> 6) == LEAP_NOT_SYNCHRONIZED)
    {
        return false;
    }
    // Stratum 0 is a refusal
    if (data[STRATUM_OFFSET] == 0 || data[STRATUM_OFFSET] > STRATUM_MAX || memcmp(data + ORIGINATE_OFFSET, cookie, sizeof(cookie)) != 0)
    {
        return false;
    }
    unsigned long long seconds = read_big_endian(data + TRANSMIT_OFFSET);
    const unsigned long long fraction = read_big_endian(data + TRANSMIT_OFFSET + 4);
    if (seconds == 0)
    {
        return false;
    }
    // The 32 bits start again in 2036: without the highest it's after that
    if ((seconds & 0x80000000ULL) == 0)
    {
        seconds += 0x100000000ULL;
    }
    time = (seconds + SECONDS_1601_TO_1900) * TICKS_PER_SECOND + ((fraction * TICKS_PER_SECOND) >> 32);
    return true;
}
