#include "eeprom_image.h"
#include "factory_settings.h"
#include "little_endian.h"
#include <ctype.h>
#include <string.h>

static const size_t HASH = 0;
static const size_t ENCRYPTED = 0x14;
static const size_t ENCRYPTED_SIZE = 0x1C;
static const size_t SERIAL_NUMBER = 0x34;
static const size_t MAC_ADDRESS = 0x40;
static const size_t ONLINE_KEY = 0x48;

static const size_t OWNER_CHECKSUM = 0x60;
static const size_t OWNER_SETTINGS = 0x64;

// In the encrypted part, after eight random bytes
static const size_t HARD_DISK_KEY = 8;
static const size_t GAME_REGION = 24;

static std::string to_hex(const unsigned char *bytes, size_t size)
{
    static const char digits[] = "0123456789ABCDEF";
    std::string text;
    for (size_t i = 0; i < size; i++)
    {
        text += digits[bytes[i] >> 4];
        text += digits[bytes[i] & 15];
    }
    return text;
}

static unsigned char digit_value(char digit)
{
    return (unsigned char)(isdigit((unsigned char)digit) ? digit - '0' : digit - 'A' + 10);
}

static void from_hex(const std::string &text, unsigned char *bytes)
{
    for (size_t i = 0; i + 1 < text.size(); i += 2)
    {
        bytes[i / 2] = (unsigned char)((digit_value(text[i]) << 4) | digit_value(text[i + 1]));
    }
}

// Without what can be between digits. False if there is anything else.
static bool parse_hex(const std::string &text, size_t length, std::string &digits)
{
    std::string found;
    for (size_t i = 0; i < text.size(); i++)
    {
        const unsigned char character = (unsigned char)text[i];
        if (isxdigit(character))
        {
            found += (char)toupper(character);
        }
        else if (strchr(" :-", character) == NULL)
        {
            return false;
        }
    }
    if (found.size() != length)
    {
        return false;
    }
    digits = found;
    return true;
}

// RC4, which decrypts what it encrypted
static void cipher(const unsigned char key[HASH_SIZE], unsigned char *data, size_t size)
{
    unsigned char state[256];
    for (int i = 0; i < 256; i++)
    {
        state[i] = (unsigned char)i;
    }
    unsigned char other = 0;
    for (int i = 0; i < 256; i++)
    {
        const unsigned char value = state[i];
        other = (unsigned char)(other + value + key[i % HASH_SIZE]);
        state[i] = state[other];
        state[other] = value;
    }
    unsigned char position = 0;
    other = 0;
    for (size_t i = 0; i < size; i++)
    {
        position++;
        const unsigned char value = state[position];
        other = (unsigned char)(other + value);
        state[position] = state[other];
        state[other] = value;
        data[i] ^= state[(unsigned char)(state[position] + value)];
    }
}

static void cipher_with(const EepromKey &key, const unsigned char hash[HASH_SIZE], unsigned char data[ENCRYPTED_SIZE])
{
    unsigned char cipher_key[HASH_SIZE];
    key.hash.Sign(key.key, hash, HASH_SIZE, cipher_key);
    cipher(cipher_key, data, ENCRYPTED_SIZE);
}

// False if it was encrypted with another key
static bool decrypt(const unsigned char *eeprom, const EepromKey &key, unsigned char data[ENCRYPTED_SIZE])
{
    unsigned char hash[HASH_SIZE];
    memcpy(data, eeprom + ENCRYPTED, ENCRYPTED_SIZE);
    cipher_with(key, eeprom + HASH, data);
    key.hash.Sign(key.key, data, ENCRYPTED_SIZE, hash);
    return memcmp(hash, eeprom + HASH, HASH_SIZE) == 0;
}

static void encrypt(const unsigned char data[ENCRYPTED_SIZE], const EepromKey &key, unsigned char *eeprom)
{
    key.hash.Sign(key.key, data, ENCRYPTED_SIZE, eeprom + HASH);
    memcpy(eeprom + ENCRYPTED, data, ENCRYPTED_SIZE);
    cipher_with(key, eeprom + HASH, eeprom + ENCRYPTED);
}

bool operator==(const ConsoleIdentity &a, const ConsoleIdentity &b)
{
    return a.serial_number == b.serial_number && a.mac_address == b.mac_address && a.online_key == b.online_key && a.hard_disk_key == b.hard_disk_key &&
           a.game_region == b.game_region;
}

bool ParseSerialNumber(const std::string &text, std::string &serial_number)
{
    std::string digits;
    if (!parse_hex(text, SERIAL_NUMBER_LENGTH, digits) || digits.find_first_of("ABCDEF") != std::string::npos)
    {
        return false;
    }
    serial_number = digits;
    return true;
}

bool ParseMacAddress(const std::string &text, std::string &mac_address)
{
    std::string digits;
    const bool is_address = parse_hex(text, MAC_ADDRESS_LENGTH, digits) && digits != std::string(MAC_ADDRESS_LENGTH, '0');
    // An odd first byte is for messages to many
    if (!is_address || (digit_value(digits[1]) & 1) != 0)
    {
        return false;
    }
    mac_address = digits;
    return true;
}

bool ParseConsoleKey(const std::string &text, std::string &key)
{
    return parse_hex(text, CONSOLE_KEY_LENGTH, key);
}

std::string FormatMacAddress(const std::string &mac_address)
{
    std::string text;
    for (size_t i = 0; i < mac_address.size(); i += 2)
    {
        text += (i == 0 ? "" : ":") + mac_address.substr(i, 2);
    }
    return text;
}

EepromImage::EepromImage()
{
    memset(m_bytes, 0, sizeof(m_bytes));
}

EepromImage::EepromImage(const unsigned char *bytes)
{
    memcpy(m_bytes, bytes, sizeof(m_bytes));
}

bool EepromImage::IsFactoryPartValid() const
{
    return IsFactorySectionValid(m_bytes + FACTORY_SECTION_START);
}

bool EepromImage::IsEncryptedWith(const EepromKey &key) const
{
    unsigned char data[ENCRYPTED_SIZE];
    return decrypt(m_bytes, key, data);
}

ConsoleIdentity EepromImage::Identity(const EepromKey &key) const
{
    ConsoleIdentity identity;
    identity.serial_number = std::string((const char *)m_bytes + SERIAL_NUMBER, SERIAL_NUMBER_LENGTH);
    identity.mac_address = to_hex(m_bytes + MAC_ADDRESS, MAC_ADDRESS_LENGTH / 2);
    identity.online_key = to_hex(m_bytes + ONLINE_KEY, CONSOLE_KEY_LENGTH / 2);
    identity.game_region = 0;
    unsigned char data[ENCRYPTED_SIZE];
    if (decrypt(m_bytes, key, data))
    {
        identity.hard_disk_key = to_hex(data + HARD_DISK_KEY, CONSOLE_KEY_LENGTH / 2);
        identity.game_region = ReadLittle32(data + GAME_REGION);
    }
    return identity;
}

// data is the encrypted part before encryption
static void put_identity(const ConsoleIdentity &identity, unsigned char *data)
{
    from_hex(identity.hard_disk_key, data + HARD_DISK_KEY);
    WriteLittle32(data + GAME_REGION, identity.game_region);
}

EepromImage::EepromImage(const ConsoleIdentity &identity, const EepromKey &key)
{
    unsigned char data[ENCRYPTED_SIZE] = {0};
    memset(m_bytes, 0, sizeof(m_bytes));
    put_identity(identity, data);
    encrypt(data, key, m_bytes);
    SetIdentity(identity, key);
}

void EepromImage::SetIdentity(const ConsoleIdentity &identity, const EepromKey &key)
{
    memcpy(m_bytes + SERIAL_NUMBER, identity.serial_number.data(), SERIAL_NUMBER_LENGTH);
    from_hex(identity.mac_address, m_bytes + MAC_ADDRESS);
    from_hex(identity.online_key, m_bytes + ONLINE_KEY);
    UpdateFactoryChecksum(m_bytes + FACTORY_SECTION_START);

    unsigned char data[ENCRYPTED_SIZE];
    if (decrypt(m_bytes, key, data))
    {
        put_identity(identity, data);
        encrypt(data, key, m_bytes);
    }
}

void EepromImage::ResetOwnerSettings()
{
    // This checksum says that there are none
    memset(m_bytes + OWNER_CHECKSUM, 0xFF, OWNER_SETTINGS - OWNER_CHECKSUM);
    memset(m_bytes + OWNER_SETTINGS, 0, EEPROM_SETTINGS_END - OWNER_SETTINGS);
}
