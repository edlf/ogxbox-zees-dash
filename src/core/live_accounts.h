#ifndef LIVE_ACCOUNTS_H_
#define LIVE_ACCOUNTS_H_

// Xbox Live accounts as the Xbox keeps them, so the Xbox dashboard and games
// find what is copied here. No XDK headers.

#include "keyed_hash.h"
#include <string>
#include <vector>

const size_t ACCOUNT_KEY_SIZE = HASH_KEY_SIZE;

// The console's algorithms: its kernel has them
class AccountCrypto : public KeyedHash
{
  public:
    // Triple DES in CBC mode over 16 bytes. The key's parity bits aren't set.
    virtual void Cipher(bool encrypt, const unsigned char key[24], const unsigned char iv[8], unsigned char data[16]) = 0;
};

const size_t ACCOUNT_RECORD_SIZE = 0x6C;

struct LiveAccount
{
    unsigned char record[ACCOUNT_RECORD_SIZE]; // Unsigned, its key readable

    std::string Gamertag() const;
    bool AsksForPasscode() const;
    bool IsSame(const LiveAccount &other) const;
};

// The hard disk's accounts, signed with the console's own key

const int HARD_DISK_ACCOUNTS_MAX = 8;
const size_t ACCOUNT_SECTOR_SIZE = 512;
// An index, then one sector for each account
const int ACCOUNT_SECTORS = 1 + HARD_DISK_ACCOUNTS_MAX;

class HardDiskAccounts
{
  public:
    HardDiskAccounts(AccountCrypto &crypto, const unsigned char console_key[ACCOUNT_KEY_SIZE]);

    // ACCOUNT_SECTORS of them. Damaged ones count as empty.
    void Load(const unsigned char *sectors);
    std::vector<LiveAccount> List() const;
    // Over the same account if it's there. random is for its encryption.
    // Returns its sector, or -1 if there is no room.
    int Add(const LiveAccount &account, const unsigned char random[8]);
    // Only changes the index. False if it isn't there.
    bool Remove(const LiveAccount &account);
    // To write back: an account's before the index's, which is 0
    const unsigned char *Sector(int sector) const
    {
        return m_sectors[sector];
    }

  private:
    unsigned char *IndexEntry(int slot);
    const unsigned char *IndexEntry(int slot) const;
    bool Read(int slot, LiveAccount &account) const;
    int Find(const LiveAccount &account) const;

    AccountCrypto &m_crypto;
    unsigned char m_console_key[ACCOUNT_KEY_SIZE];
    unsigned char m_sectors[ACCOUNT_SECTORS][ACCOUNT_SECTOR_SIZE];
};

// A memory unit's only account, signed so that any console reads it

// Where it is in the unit's first sector
const size_t UNIT_ACCOUNT_OFFSET = 80;

// False if there is none
bool ReadUnitAccount(AccountCrypto &crypto, const unsigned char record[ACCOUNT_RECORD_SIZE], LiveAccount &account);
void MakeUnitAccount(AccountCrypto &crypto, const LiveAccount &account, unsigned char record[ACCOUNT_RECORD_SIZE]);

#endif // LIVE_ACCOUNTS_H_
