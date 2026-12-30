#include "eeprom_image.h"
#include "factory_settings.h"
#include <gtest/gtest.h>
#include <string.h>
#include <windows.h>
#include <bcrypt.h>

class HashOfWindows : public KeyedHash
{
  public:
    void Sign(const unsigned char key[HASH_KEY_SIZE], const unsigned char *data, size_t size, unsigned char digest[HASH_SIZE])
    {
        EXPECT_EQ(0, BCryptHash(BCRYPT_HMAC_SHA1_ALG_HANDLE, (PUCHAR)key, HASH_KEY_SIZE, (PUCHAR)data, (ULONG)size, digest, HASH_SIZE));
    }
};

// Made with Python's hmac and its own RC4, with the key 1 to 16
static const unsigned char g_EncryptedPart[] = {0x08,
                                                0x0B,
                                                0x3D,
                                                0x7D,
                                                0x85,
                                                0x9C,
                                                0x5C,
                                                0x40,
                                                0xBB,
                                                0x8C,
                                                0x93,
                                                0x67,
                                                0x74,
                                                0x88,
                                                0x4E,
                                                0x58,
                                                0xB6,
                                                0xD2,
                                                0x22,
                                                0xF4,
                                                0x2D,
                                                0xF6,
                                                0xBF,
                                                0x90,
                                                0xEC,
                                                0x9B,
                                                0x4F,
                                                0xFB,
                                                0x46,
                                                0xA5,
                                                0x28,
                                                0x8C,
                                                0x62,
                                                0x46,
                                                0x61,
                                                0x09,
                                                0xC5,
                                                0x9F,
                                                0x67,
                                                0x57,
                                                0xAF,
                                                0x42,
                                                0xE2,
                                                0xE0,
                                                0x0D,
                                                0x4C,
                                                0xF1,
                                                0x7B};

static const unsigned char g_Key[HASH_KEY_SIZE] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
static const unsigned char g_OtherKey[HASH_KEY_SIZE] = {1};

static ConsoleIdentity make_identity()
{
    const ConsoleIdentity identity = {"116356214109", "0050F2010203", "00112233445566778899AABBCCDDEEFF", "0F0E0D0C0B0A09080706050403020100", 1};
    return identity;
}

class Eeprom : public testing::Test
{
  protected:
    Eeprom() : m_key(EepromKey{m_hash, g_Key}), m_image(make_identity(), m_key)
    {
    }

    HashOfWindows m_hash;
    const EepromKey m_key;
    EepromImage m_image;
};

TEST_F(Eeprom, DecryptsWhatOtherCodeEncrypted)
{
    unsigned char bytes[EEPROM_SIZE] = {0};
    memcpy(bytes, g_EncryptedPart, sizeof(g_EncryptedPart));
    const ConsoleIdentity identity = EepromImage(bytes).Identity(m_key);
    EXPECT_EQ("A0A1A2A3A4A5A6A7A8A9AAABACADAEAF", identity.hard_disk_key);
    EXPECT_EQ(4u, identity.game_region);
}

TEST_F(Eeprom, EncryptsLikeOtherCode)
{
    unsigned char bytes[EEPROM_SIZE] = {0};
    memcpy(bytes, g_EncryptedPart, sizeof(g_EncryptedPart));
    EepromImage image(bytes);
    image.SetIdentity(make_identity(), m_key);
    ConsoleIdentity first = make_identity();
    first.hard_disk_key = "A0A1A2A3A4A5A6A7A8A9AAABACADAEAF";
    first.game_region = 4;
    image.SetIdentity(first, m_key);
    EXPECT_EQ(0, memcmp(image.Bytes(), g_EncryptedPart, sizeof(g_EncryptedPart)));
}

TEST_F(Eeprom, ReadsTheIdentityItWrote)
{
    EXPECT_TRUE(m_image.Identity(m_key) == make_identity());
}

TEST_F(Eeprom, IsValidAfterAChange)
{
    ConsoleIdentity identity = make_identity();
    identity.mac_address = "0050F2ABCDEF";
    m_image.SetIdentity(identity, m_key);
    EXPECT_TRUE(m_image.IsFactoryPartValid());
    EXPECT_TRUE(m_image.IsEncryptedWith(m_key));
}

TEST_F(Eeprom, KeepsTheRestInAChange)
{
    unsigned char bytes[EEPROM_SIZE];
    memcpy(bytes, m_image.Bytes(), sizeof(bytes));
    memset(bytes + FACTORY_SECTION_START + FACTORY_SECTION_SIZE, 7, EEPROM_SIZE - FACTORY_SECTION_START - FACTORY_SECTION_SIZE);
    EepromImage image(bytes);
    image.SetIdentity(make_identity(), m_key);
    EXPECT_EQ(0, memcmp(image.Bytes(), bytes, sizeof(bytes)));
}

TEST_F(Eeprom, LeavesWhatItCantDecrypt)
{
    const EepromKey other = {m_hash, g_OtherKey};
    unsigned char before[FACTORY_SECTION_START];
    memcpy(before, m_image.Bytes(), sizeof(before));
    const ConsoleIdentity identity = m_image.Identity(other);
    m_image.SetIdentity(identity, other);
    EXPECT_EQ("", identity.hard_disk_key);
    EXPECT_EQ(0, memcmp(m_image.Bytes(), before, sizeof(before)));
}

TEST_F(Eeprom, KeepsItsIdentityInAReset)
{
    m_image.ResetOwnerSettings();
    EXPECT_TRUE(m_image.Identity(m_key) == make_identity());
    EXPECT_TRUE(m_image.IsFactoryPartValid());
}

TEST_F(Eeprom, HasNoOwnersSettingsAfterAReset)
{
    unsigned char bytes[EEPROM_SIZE];
    memset(bytes, 7, sizeof(bytes));
    EepromImage image(bytes);
    image.ResetOwnerSettings();
    EXPECT_EQ(0xFF, image.Bytes()[0x60]);
    EXPECT_EQ(0, image.Bytes()[0x90]);
    EXPECT_EQ(7, image.Bytes()[EEPROM_SETTINGS_END]);
}

TEST_F(Eeprom, NoticesDamage)
{
    unsigned char bytes[EEPROM_SIZE];
    memcpy(bytes, m_image.Bytes(), sizeof(bytes));
    bytes[0x20] ^= 1;
    bytes[0x40] ^= 1;
    EXPECT_FALSE(EepromImage(bytes).IsEncryptedWith(m_key));
    EXPECT_FALSE(EepromImage(bytes).IsFactoryPartValid());
}

TEST(EepromText, MacAddressesCanHaveColons)
{
    std::string address;
    EXPECT_TRUE(ParseMacAddress("00:50:f2:01:02:0a", address));
    EXPECT_EQ("0050F201020A", address);
    EXPECT_EQ("00:50:F2:01:02:0A", FormatMacAddress(address));
}

TEST(EepromText, AddressesNoConsoleCanHaveArentTaken)
{
    std::string address = "0050F2010203";
    EXPECT_FALSE(ParseMacAddress("0150F2010203", address));
    EXPECT_FALSE(ParseMacAddress("000000000000", address));
    EXPECT_FALSE(ParseMacAddress("0050F20102", address));
    EXPECT_EQ("0050F2010203", address);
}

TEST(EepromText, SerialNumbersAre12Digits)
{
    std::string serial;
    EXPECT_TRUE(ParseSerialNumber("116356214109", serial));
    EXPECT_FALSE(ParseSerialNumber("11635621410A", serial));
    EXPECT_FALSE(ParseSerialNumber("1163562141", serial));
}

TEST(EepromText, KeysAre32HexadecimalDigits)
{
    std::string key;
    EXPECT_TRUE(ParseConsoleKey("0f0e0d0c 0b0a0908 07060504 03020100", key));
    EXPECT_EQ("0F0E0D0C0B0A09080706050403020100", key);
    EXPECT_FALSE(ParseConsoleKey("0F0E0D0C0B0A0908070605040302010G", key));
}
