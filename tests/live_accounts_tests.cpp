#include "live_accounts.h"
#include <gtest/gtest.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#pragma comment(lib, "bcrypt.lib")

// Windows's own algorithms, in place of the console's
class WindowsCrypto : public AccountCrypto
{
  public:
    void Sign(const unsigned char key[16], const unsigned char *data, size_t size, unsigned char digest[20])
    {
        EXPECT_EQ(0, BCryptHash(BCRYPT_HMAC_SHA1_ALG_HANDLE, (PUCHAR)key, 16, (PUCHAR)data, (ULONG)size, digest, 20));
    }
    void Cipher(bool encrypt, const unsigned char key[24], const unsigned char iv[8], unsigned char data[16])
    {
        BCRYPT_KEY_HANDLE handle;
        unsigned char vector[8];
        ULONG size = 0;
        memcpy(vector, iv, sizeof(vector));
        ASSERT_EQ(0, BCryptGenerateSymmetricKey(BCRYPT_3DES_CBC_ALG_HANDLE, &handle, NULL, 0, (PUCHAR)key, 24, 0));
        EXPECT_EQ(0,
                  encrypt ? BCryptEncrypt(handle, data, 16, NULL, vector, 8, data, 16, &size, 0)
                          : BCryptDecrypt(handle, data, 16, NULL, vector, 8, data, 16, &size, 0));
        BCryptDestroyKey(handle);
    }
};

static LiveAccount make_account(int id, const char *gamertag, bool passcode)
{
    LiveAccount account;
    memset(account.record, 0, sizeof(account.record));
    account.record[0] = (unsigned char)id;
    account.record[7] = 9;
    memcpy(account.record + 0x0C, gamertag, strlen(gamertag));
    account.record[0x1C] = passcode ? 1 : 0;
    memcpy(account.record + 0x24, "xbox.com", 8);
    memcpy(account.record + 0x38, "PASSPORT.NET", 12);
    for (int i = 0; i < 16; i++)
    {
        account.record[0x50 + i] = (unsigned char)(id * 16 + i);
    }
    return account;
}

class LiveAccounts : public testing::Test
{
  protected:
    LiveAccounts() : m_accounts(m_crypto, KEY)
    {
    }
    // The part that isn't the signature
    static bool HasSameContent(const LiveAccount &a, const LiveAccount &b)
    {
        return memcmp(a.record, b.record, 0x64) == 0;
    }
    std::string Tags() const
    {
        std::string tags;
        const std::vector<LiveAccount> list = m_accounts.List();
        for (size_t i = 0; i < list.size(); i++)
        {
            tags += list[i].Gamertag() + " ";
        }
        return tags;
    }

    static const unsigned char KEY[16];
    static const unsigned char RANDOM[8];
    WindowsCrypto m_crypto;
    HardDiskAccounts m_accounts;
};
const unsigned char LiveAccounts::KEY[16] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
const unsigned char LiveAccounts::RANDOM[8] = {8, 7, 6, 5, 4, 3, 2, 1};

TEST_F(LiveAccounts, KeepsWhatWasAdded)
{
    EXPECT_TRUE(m_accounts.List().empty());
    EXPECT_EQ(1, m_accounts.Add(make_account(1, "First", false), RANDOM));
    EXPECT_EQ(2, m_accounts.Add(make_account(2, "Second Tag", true), RANDOM));

    HardDiskAccounts reread(m_crypto, KEY);
    reread.Load(m_accounts.Sector(0));
    const std::vector<LiveAccount> list = reread.List();
    ASSERT_EQ(2u, list.size());
    EXPECT_EQ("First", list[0].Gamertag());
    EXPECT_FALSE(list[0].AsksForPasscode());
    EXPECT_TRUE(list[1].AsksForPasscode());
    EXPECT_TRUE(HasSameContent(list[1], make_account(2, "Second Tag", true)));
}

TEST_F(LiveAccounts, HidesTheKeyOnTheDisk)
{
    const LiveAccount account = make_account(1, "First", false);
    m_accounts.Add(account, RANDOM);
    EXPECT_EQ(0, memcmp(m_accounts.Sector(1) + 0x0C, account.record, 0x50));
    EXPECT_NE(0, memcmp(m_accounts.Sector(1) + 0x0C + 0x50, account.record + 0x50, 16));
}

TEST_F(LiveAccounts, ReplacesTheSameAccount)
{
    m_accounts.Add(make_account(1, "First", false), RANDOM);
    m_accounts.Add(make_account(2, "Second", false), RANDOM);
    EXPECT_EQ(1, m_accounts.Add(make_account(1, "Renamed", false), RANDOM));
    EXPECT_EQ("Renamed Second ", Tags());
}

TEST_F(LiveAccounts, RemovesAndReusesSlots)
{
    for (int i = 0; i < HARD_DISK_ACCOUNTS_MAX; i++)
    {
        EXPECT_EQ(1 + i, m_accounts.Add(make_account(i, "Tag", false), RANDOM));
    }
    EXPECT_EQ(-1, m_accounts.Add(make_account(20, "Ninth", false), RANDOM));
    EXPECT_TRUE(m_accounts.Remove(make_account(3, "", false)));
    EXPECT_FALSE(m_accounts.Remove(make_account(3, "", false)));
    EXPECT_EQ(7u, m_accounts.List().size());
    EXPECT_EQ(4, m_accounts.Add(make_account(20, "Ninth", false), RANDOM));
}

TEST_F(LiveAccounts, IgnoresDamagedSectorsAndOtherConsoles)
{
    m_accounts.Add(make_account(1, "First", false), RANDOM);
    m_accounts.Add(make_account(2, "Second", false), RANDOM);
    std::vector<unsigned char> sectors(m_accounts.Sector(0), m_accounts.Sector(0) + ACCOUNT_SECTORS * ACCOUNT_SECTOR_SIZE);
    const unsigned char other_key[16] = {0};
    HardDiskAccounts other(m_crypto, other_key);
    other.Load(&sectors[0]);
    EXPECT_TRUE(other.List().empty());

    sectors[512 + 0x20] ^= 1;
    m_accounts.Load(&sectors[0]);
    EXPECT_EQ("Second ", Tags());
    sectors.assign(sectors.size(), 0xFF);
    m_accounts.Load(&sectors[0]);
    EXPECT_TRUE(m_accounts.List().empty());
}

TEST_F(LiveAccounts, GoToMemoryUnitsAndBack)
{
    unsigned char record[ACCOUNT_RECORD_SIZE];
    const LiveAccount account = make_account(5, "Traveller", true);
    MakeUnitAccount(m_crypto, account, record);
    LiveAccount back;
    ASSERT_TRUE(ReadUnitAccount(m_crypto, record, back));
    EXPECT_TRUE(HasSameContent(account, back));
    EXPECT_TRUE(back.IsSame(account));

    record[0x10] ^= 1;
    EXPECT_FALSE(ReadUnitAccount(m_crypto, record, back));
    memset(record, 0, sizeof(record));
    EXPECT_FALSE(ReadUnitAccount(m_crypto, record, back));
    memset(record, 0xFF, sizeof(record));
    EXPECT_FALSE(ReadUnitAccount(m_crypto, record, back));
}
