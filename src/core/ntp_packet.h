#ifndef NTP_PACKET_H_
#define NTP_PACKET_H_

// The packets of NTP's simple form, SNTP (RFC 4330). No XDK headers.

const int NTP_PACKET_SIZE = 48;
const int NTP_COOKIE_SIZE = 8;

// The server sends the cookie back, so an answer to something else is noticed
void MakeNtpRequest(const unsigned char (&cookie)[NTP_COOKIE_SIZE], unsigned char (&packet)[NTP_PACKET_SIZE]);

// The time an answer gives, in a FILETIME's units (100 ns since 1601, UTC).
// False if it isn't the answer to that request, or the server has no good time.
bool ReadNtpReply(const unsigned char *data, int size, const unsigned char (&cookie)[NTP_COOKIE_SIZE], unsigned long long &time);

#endif // NTP_PACKET_H_
