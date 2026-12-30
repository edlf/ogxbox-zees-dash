#include "live_accounts.h"
#include <string.h>

// A record: the XDK's XONLINE_USER, whose reserved part has the account's key
// and a signature
static const size_t RECORD_ID_SIZE = 8;
static const size_t RECORD_ID_FLAGS = 0x08;
static const size_t RECORD_GAMERTAG = 0x0C;
static const size_t RECORD_GAMERTAG_SIZE = 16;
static const size_t RECORD_OPTIONS = 0x1C;
static const size_t RECORD_DOMAIN_END = 0x37;
static const size_t RECORD_REALM_END = 0x4F;
static const size_t RECORD_KEY = 0x50;
static const size_t RECORD_SIGNATURE = 0x64; // Of everything before it
static const size_t SIGNATURE_SIZE = 8;
static const unsigned char OPTION_PASSCODE = 0x01;
// The highest bits of the options say where an account was read from
static const unsigned char OPTIONS_WHERE = 0xF0;

// A sector: a mark, two versions, the data, a checksum and another mark
static const unsigned int SECTOR_MARK = 0x79132568;
static const unsigned int SECTOR_END_MARK = 0xAA550000;
static const size_t SECTOR_VERSION = 0x004;
static const size_t SECTOR_OTHER_VERSION = 0x008;
static const size_t SECTOR_DATA = 0x00C;
static const size_t SECTOR_CHECKSUM = 0x1F8;
static const size_t SECTOR_END = 0x1FC;

// The index: for each account whether it's there, and its encryption's start
static const size_t INDEX_ENTRY_SIZE = 12;
static const size_t INDEX_IV = 4;

static const unsigned char CIPHER_KEY_1[16] = {0x2B, 0xB8, 0xD9, 0xEF, 0xD2, 0x04, 0x6D, 0x9D, 0x1F, 0x39, 0xB1, 0x5B, 0x46, 0x58, 0x01, 0xD7};
static const unsigned char CIPHER_KEY_2[16] = {0x1E, 0x05, 0xD7, 0x3A, 0xA4, 0x20, 0x6A, 0x7B, 0xA0, 0x5B, 0xCD, 0xDF, 0xAD, 0x26, 0xD3, 0xDE};
// The same on every console, for memory units
static const unsigned char UNIT_CIPHER_KEY[16] = {0xA7, 0x14, 0x21, 0x3D, 0x94, 0x46, 0x1E, 0x05, 0x97, 0x6D, 0xE8, 0x35, 0x21, 0x2A, 0xE5, 0x7C};
static const unsigned char UNIT_SIGN_KEY[16] = {0x62, 0xBD, 0x92, 0xB6, 0x4F, 0x45, 0x84, 0x70, 0xD3, 0xFF, 0x4F, 0x22, 0x3C, 0x6E, 0xE7, 0xEA};
static const unsigned char UNIT_IV[8] = {0x7B, 0x35, 0xA8, 0xB7, 0x27, 0xED, 0x43, 0x7A};

struct RecordKeys
{
    const unsigned char *cipher; // What the real key is made from
    const unsigned char *sign;
    const unsigned char *iv;
};

static unsigned int get_number(const unsigned char *data)
{
    return data[0] | (data[1] << 8) | (data[2] << 16) | ((unsigned int)data[3] << 24);
}

static void put_number(unsigned char *data, unsigned int value)
{
    for (int i = 0; i < 4; i++)
    {
        data[i] = (unsigned char)(value >> (8 * i));
    }
}

// Accounts

std::string LiveAccount::Gamertag() const
{
    std::string tag;
    for (size_t i = 0; i < RECORD_GAMERTAG_SIZE && record[RECORD_GAMERTAG + i] != 0; i++)
    {
        tag += (char)record[RECORD_GAMERTAG + i];
    }
    return tag;
}

bool LiveAccount::AsksForPasscode() const
{
    return (record[RECORD_OPTIONS] & OPTION_PASSCODE) != 0;
}

bool LiveAccount::IsSame(const LiveAccount &other) const
{
    return memcmp(record, other.record, RECORD_ID_SIZE) == 0;
}

static void cipher_record(AccountCrypto &crypto, bool encrypt, const RecordKeys &keys, unsigned char *record)
{
    unsigned char digest[20];
    unsigned char key[24];
    crypto.Sign(CIPHER_KEY_1, keys.cipher, ACCOUNT_KEY_SIZE, digest);
    memcpy(key, digest, 4);
    crypto.Sign(CIPHER_KEY_2, keys.cipher, ACCOUNT_KEY_SIZE, digest);
    memcpy(key + 4, digest, sizeof(digest));
    crypto.Cipher(encrypt, key, keys.iv, record + RECORD_KEY);
}

static void sign_record(AccountCrypto &crypto, const RecordKeys &keys, unsigned char *record)
{
    unsigned char digest[20];
    record[RECORD_OPTIONS + 3] &= ~OPTIONS_WHERE;
    put_number(record + RECORD_ID_FLAGS, 0);
    crypto.Sign(keys.sign, record, RECORD_SIGNATURE, digest);
    memcpy(record + RECORD_SIGNATURE, digest, SIGNATURE_SIZE);
    cipher_record(crypto, true, keys, record);
}

static bool open_record(AccountCrypto &crypto, const RecordKeys &keys, const unsigned char *signed_record, LiveAccount &account)
{
    unsigned char *record = account.record;
    unsigned char digest[20];
    memcpy(record, signed_record, ACCOUNT_RECORD_SIZE);
    cipher_record(crypto, false, keys, record);
    crypto.Sign(keys.sign, record, RECORD_SIGNATURE, digest);
    return memcmp(record + RECORD_SIGNATURE, digest, SIGNATURE_SIZE) == 0 && (record[RECORD_OPTIONS + 3] & OPTIONS_WHERE) == 0 &&
           get_number(record + RECORD_ID_FLAGS) == 0 && record[RECORD_GAMERTAG + RECORD_GAMERTAG_SIZE - 1] == 0 && record[RECORD_DOMAIN_END] == 0 &&
           record[RECORD_REALM_END] == 0;
}

// Sectors

static unsigned int sector_checksum(const unsigned char *sector)
{
    unsigned long long sum = 0;
    for (size_t i = 0; i < ACCOUNT_SECTOR_SIZE; i += 4)
    {
        sum += (i == SECTOR_CHECKSUM) ? 0 : get_number(sector + i);
    }
    sum = (sum & 0xFFFFFFFF) + (sum >> 32);
    return ~(unsigned int)(sum + (sum >> 32));
}

static bool is_sector_good(const unsigned char *sector)
{
    return get_number(sector) == SECTOR_MARK && get_number(sector + SECTOR_VERSION) != 0 && get_number(sector + SECTOR_OTHER_VERSION) != 0 &&
           get_number(sector + SECTOR_END) == SECTOR_END_MARK && get_number(sector + SECTOR_CHECKSUM) == sector_checksum(sector);
}

static void seal_sector(unsigned char *sector)
{
    put_number(sector, SECTOR_MARK);
    put_number(sector + SECTOR_VERSION, 1);
    put_number(sector + SECTOR_OTHER_VERSION, 1);
    put_number(sector + SECTOR_END, SECTOR_END_MARK);
    put_number(sector + SECTOR_CHECKSUM, sector_checksum(sector));
}

HardDiskAccounts::HardDiskAccounts(AccountCrypto &crypto, const unsigned char console_key[ACCOUNT_KEY_SIZE]) : m_crypto(crypto)
{
    memcpy(m_console_key, console_key, sizeof(m_console_key));
    memset(m_sectors, 0, sizeof(m_sectors));
}

void HardDiskAccounts::Load(const unsigned char *sectors)
{
    memcpy(m_sectors, sectors, sizeof(m_sectors));
    for (int i = 0; i < ACCOUNT_SECTORS; i++)
    {
        if (!is_sector_good(m_sectors[i]))
        {
            memset(m_sectors[i], 0, ACCOUNT_SECTOR_SIZE);
        }
    }
}

unsigned char *HardDiskAccounts::IndexEntry(int slot)
{
    return m_sectors[0] + SECTOR_DATA + slot * INDEX_ENTRY_SIZE;
}

const unsigned char *HardDiskAccounts::IndexEntry(int slot) const
{
    return m_sectors[0] + SECTOR_DATA + slot * INDEX_ENTRY_SIZE;
}

// False if the slot is empty or its account isn't good
bool HardDiskAccounts::Read(int slot, LiveAccount &account) const
{
    const RecordKeys keys = {m_console_key, m_console_key, IndexEntry(slot) + INDEX_IV};
    return get_number(IndexEntry(slot)) != 0 && open_record(m_crypto, keys, m_sectors[1 + slot] + SECTOR_DATA, account);
}

int HardDiskAccounts::Find(const LiveAccount &account) const
{
    for (int slot = 0; slot < HARD_DISK_ACCOUNTS_MAX; slot++)
    {
        LiveAccount found;
        if (Read(slot, found) && found.IsSame(account))
        {
            return slot;
        }
    }
    return -1;
}

std::vector<LiveAccount> HardDiskAccounts::List() const
{
    std::vector<LiveAccount> accounts;
    for (int slot = 0; slot < HARD_DISK_ACCOUNTS_MAX; slot++)
    {
        LiveAccount account;
        if (Read(slot, account))
        {
            accounts.push_back(account);
        }
    }
    return accounts;
}

int HardDiskAccounts::Add(const LiveAccount &account, const unsigned char random[8])
{
    int slot = Find(account);
    LiveAccount other;
    for (int i = 0; i < HARD_DISK_ACCOUNTS_MAX && slot < 0; i++)
    {
        slot = Read(i, other) ? -1 : i;
    }
    if (slot < 0)
    {
        return -1;
    }
    unsigned char *sector = m_sectors[1 + slot];
    unsigned char *entry = IndexEntry(slot);
    memcpy(entry + INDEX_IV, random, INDEX_ENTRY_SIZE - INDEX_IV);
    put_number(entry, 1);
    const RecordKeys keys = {m_console_key, m_console_key, entry + INDEX_IV};
    memcpy(sector + SECTOR_DATA, account.record, ACCOUNT_RECORD_SIZE);
    sign_record(m_crypto, keys, sector + SECTOR_DATA);
    seal_sector(sector);
    seal_sector(m_sectors[0]);
    return 1 + slot;
}

bool HardDiskAccounts::Remove(const LiveAccount &account)
{
    const int slot = Find(account);
    if (slot >= 0)
    {
        memset(IndexEntry(slot), 0, INDEX_ENTRY_SIZE);
        seal_sector(m_sectors[0]);
    }
    return slot >= 0;
}

// Memory units

static const RecordKeys UNIT_KEYS = {UNIT_CIPHER_KEY, UNIT_SIGN_KEY, UNIT_IV};

bool ReadUnitAccount(AccountCrypto &crypto, const unsigned char record[ACCOUNT_RECORD_SIZE], LiveAccount &account)
{
    return open_record(crypto, UNIT_KEYS, record, account);
}

void MakeUnitAccount(AccountCrypto &crypto, const LiveAccount &account, unsigned char record[ACCOUNT_RECORD_SIZE])
{
    memcpy(record, account.record, ACCOUNT_RECORD_SIZE);
    sign_record(crypto, UNIT_KEYS, record);
}
