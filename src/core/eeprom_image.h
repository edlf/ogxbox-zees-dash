#ifndef EEPROM_IMAGE_H_
#define EEPROM_IMAGE_H_

// The console's EEPROM: what the factory wrote, partly encrypted, then the
// settings its owner made. No XDK headers.

#include "keyed_hash.h"
#include <string>

const size_t EEPROM_SIZE = 256;
// What is after it belongs to the console's memory chips, not to its owner
const size_t EEPROM_SETTINGS_END = 0xC0;

const size_t SERIAL_NUMBER_LENGTH = 12;
const size_t MAC_ADDRESS_LENGTH = 12;
const size_t CONSOLE_KEY_LENGTH = 32;

// The numbers and keys in hexadecimal digits, without spaces
struct ConsoleIdentity
{
    std::string serial_number; // Decimal digits
    std::string mac_address;
    std::string online_key;
    std::string hard_disk_key; // Empty if it can't be decrypted, and the region 0
    unsigned int game_region;  // XC_GAME_REGION_NA and so on
};

bool operator==(const ConsoleIdentity &a, const ConsoleIdentity &b);

// What was typed, in the form above: false if it can't be one
bool ParseSerialNumber(const std::string &text, std::string &serial_number);
// With or without ":" or "-" in between
bool ParseMacAddress(const std::string &text, std::string &mac_address);
bool ParseConsoleKey(const std::string &text, std::string &key);
// "00:50:F2:01:02:03"
std::string FormatMacAddress(const std::string &mac_address);

// Encrypts a part of the EEPROM. Consoles of other versions have another.
struct EepromKey
{
    KeyedHash &hash;
    const unsigned char *key; // HASH_KEY_SIZE bytes
};

class EepromImage
{
  public:
    EepromImage();
    explicit EepromImage(const unsigned char *bytes);
    // For a console that has none
    EepromImage(const ConsoleIdentity &identity, const EepromKey &key);

    const unsigned char *Bytes() const
    {
        return m_bytes;
    }

    // A console only starts with one that has both right
    bool IsFactoryPartValid() const;
    bool IsEncryptedWith(const EepromKey &key) const;

    ConsoleIdentity Identity(const EepromKey &key) const;
    // Leaves what it can't decrypt as it is
    void SetIdentity(const ConsoleIdentity &identity, const EepromKey &key);

    // To what it was when the console left the factory
    void ResetOwnerSettings();

  private:
    unsigned char m_bytes[EEPROM_SIZE];
};

#endif // EEPROM_IMAGE_H_
