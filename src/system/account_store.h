#ifndef ACCOUNT_STORE_H_
#define ACCOUNT_STORE_H_

#include "drives.h"
#include "live_accounts.h"
#include <string>
#include <vector>

// The hard disk's algorithms, from the kernel
class KernelCrypto : public AccountCrypto
{
  public:
    void Sign(const unsigned char key[ACCOUNT_KEY_SIZE], const unsigned char *data, size_t size, unsigned char digest[20]);
    void Cipher(bool encrypt, const unsigned char key[24], const unsigned char iv[8], unsigned char data[16]);
};

// The Xbox Live accounts on the hard disk and memory units
class AccountStore
{
  public:
    explicit AccountStore(const Drives &drives);

    // A memory unit has one at most. False if the drive can't be read.
    bool Read(char letter, std::vector<LiveAccount> &accounts);
    // On the hard disk over the same account if it's there, on a memory unit
    // over any. Both return what went wrong, or nothing.
    std::string Add(char letter, const LiveAccount &account);
    std::string Remove(char letter, const LiveAccount &account);

  private:
    std::string WriteUnit(char letter, const unsigned char *record);

    const Drives &m_drives;
    KernelCrypto m_crypto;
};

#endif // ACCOUNT_STORE_H_
