#include "account_store.h"
#include "kernel.h"
#include "raw_device.h"
#include "text_utils.h"
#include "translation.h"

static const char HARD_DISK_LETTER = 'E';
// Before the first partition: settings the kernel and the dashboard share
static const char HARD_DISK[] = "\\Device\\Harddisk0\\Partition0";
static const unsigned long long ACCOUNTS_START = 11 * ACCOUNT_SECTOR_SIZE;

// A memory unit's first bytes, up to its allocation table
static const DWORD UNIT_HEADER_SIZE = 4096;
static const char UNIT_MARK[] = "FATX";

static const ULONG CIPHER_TRIPLE_DES = 1;
static const DWORD CIPHER_TABLE_SIZE = 3 * 128;

static const char READ_PROBLEM[] = "The accounts can't be read.";
static const char WRITE_PROBLEM[] = "The account can't be written.";

void KernelCrypto::Sign(const unsigned char key[ACCOUNT_KEY_SIZE], const unsigned char *data, size_t size, unsigned char digest[20])
{
    XcHMAC(key, ACCOUNT_KEY_SIZE, data, (ULONG)size, NULL, 0, digest);
}

void KernelCrypto::Cipher(bool encrypt, const unsigned char key[24], const unsigned char iv[8], unsigned char data[16])
{
    ULONG table[CIPHER_TABLE_SIZE / sizeof(ULONG)];
    unsigned char odd_key[24];
    unsigned char feedback[8];
    unsigned char result[16];
    memcpy(odd_key, key, sizeof(odd_key));
    memcpy(feedback, iv, sizeof(feedback));
    XcDESKeyParity(odd_key, sizeof(odd_key));
    XcKeyTable(CIPHER_TRIPLE_DES, (UCHAR *)table, odd_key);
    XcBlockCryptCBC(CIPHER_TRIPLE_DES, sizeof(result), result, data, (UCHAR *)table, encrypt ? 1 : 0, feedback);
    memcpy(data, result, sizeof(result));
}

// Different every time, which is all an encryption's start has to be
static void make_random(AccountCrypto &crypto, unsigned char random[8])
{
    LARGE_INTEGER now[2];
    unsigned char digest[20];
    QueryPerformanceCounter(&now[0]);
    GetSystemTimeAsFileTime((FILETIME *)&now[1]);
    crypto.Sign(XboxHDKey, (const unsigned char *)now, sizeof(now), digest);
    memcpy(random, digest, 8);
}

static bool load_hard_disk(RawDevice &disk, HardDiskAccounts &accounts)
{
    std::vector<unsigned char> sectors(ACCOUNT_SECTORS * ACCOUNT_SECTOR_SIZE);
    if (!disk.Open(HARD_DISK) || !disk.Read(ACCOUNTS_START, &sectors[0], (DWORD)sectors.size()))
    {
        return false;
    }
    accounts.Load(&sectors[0]);
    return true;
}

static bool write_sector(RawDevice &disk, const HardDiskAccounts &accounts, int sector)
{
    return disk.Write(ACCOUNTS_START + sector * ACCOUNT_SECTOR_SIZE, accounts.Sector(sector), ACCOUNT_SECTOR_SIZE);
}

static bool read_unit_header(RawDevice &unit, std::vector<unsigned char> &header)
{
    header.resize(UNIT_HEADER_SIZE);
    return unit.Read(0, &header[0], UNIT_HEADER_SIZE) && memcmp(&header[0], UNIT_MARK, sizeof(UNIT_MARK) - 1) == 0;
}

AccountStore::AccountStore(const Drives &drives) : m_drives(drives)
{
}

bool AccountStore::Read(char letter, std::vector<LiveAccount> &accounts)
{
    accounts.clear();
    RawDevice device;
    if (letter == HARD_DISK_LETTER)
    {
        HardDiskAccounts on_disk(m_crypto, XboxHDKey);
        const bool ok = load_hard_disk(device, on_disk);
        accounts = on_disk.List();
        return ok;
    }
    std::vector<unsigned char> header;
    LiveAccount account;
    const std::string path = m_drives.External().Dismount(letter);
    if (path.empty() || !device.Open(path) || !read_unit_header(device, header))
    {
        return false;
    }
    if (ReadUnitAccount(m_crypto, &header[UNIT_ACCOUNT_OFFSET], account))
    {
        accounts.push_back(account);
    }
    return true;
}

// The unit's file system keeps the same sectors in memory, so it has to forget
// them before and after
std::string AccountStore::WriteUnit(char letter, const unsigned char *record)
{
    std::string problem;
    const std::string path = m_drives.External().Dismount(letter);
    {
        RawDevice unit;
        std::vector<unsigned char> header;
        if (path.empty() || !unit.Open(path) || !read_unit_header(unit, header))
        {
            return READ_PROBLEM;
        }
        memcpy(&header[UNIT_ACCOUNT_OFFSET], record, ACCOUNT_RECORD_SIZE);
        problem = unit.Write(0, &header[0], UNIT_HEADER_SIZE) ? "" : WRITE_PROBLEM;
    }
    m_drives.External().Dismount(letter);
    return problem;
}

std::string AccountStore::Add(char letter, const LiveAccount &account)
{
    if (letter != HARD_DISK_LETTER)
    {
        unsigned char record[ACCOUNT_RECORD_SIZE];
        MakeUnitAccount(m_crypto, account, record);
        return WriteUnit(letter, record);
    }
    RawDevice disk;
    HardDiskAccounts accounts(m_crypto, XboxHDKey);
    unsigned char random[8];
    if (!load_hard_disk(disk, accounts))
    {
        return READ_PROBLEM;
    }
    make_random(m_crypto, random);
    const int sector = accounts.Add(account, random);
    if (sector < 0)
    {
        return FormatText(Translated("The hard disk already has %d accounts. Delete one first."), HARD_DISK_ACCOUNTS_MAX);
    }
    return write_sector(disk, accounts, sector) && write_sector(disk, accounts, 0) ? "" : WRITE_PROBLEM;
}

std::string AccountStore::Remove(char letter, const LiveAccount &account)
{
    if (letter != HARD_DISK_LETTER)
    {
        const unsigned char empty[ACCOUNT_RECORD_SIZE] = {0};
        std::vector<LiveAccount> there;
        const bool is_there = Read(letter, there) && !there.empty() && there[0].IsSame(account);
        return is_there ? WriteUnit(letter, empty) : READ_PROBLEM;
    }
    RawDevice disk;
    HardDiskAccounts accounts(m_crypto, XboxHDKey);
    if (!load_hard_disk(disk, accounts) || !accounts.Remove(account))
    {
        return READ_PROBLEM;
    }
    return write_sector(disk, accounts, 0) ? "" : WRITE_PROBLEM;
}
