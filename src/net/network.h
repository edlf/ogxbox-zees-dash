#ifndef NETWORK_H_
#define NETWORK_H_

#include <string>

// The Xbox's network, with the address the console's own settings give it
class Network
{
  public:
    Network();

    // Returns at once; the address comes later
    void Start();
    // Asks the stack; call it now and then
    void Update();

    bool HasAddress() const
    {
        return !m_address.empty();
    }
    // "192.168.0.5", empty until there is one
    const std::string &Address() const
    {
        return m_address;
    }
    static bool IsCableConnected();
    // "100 Mbit/s, full duplex", "no cable"
    static std::string DescribeCable();
    static std::string MacAddress();

  private:
    bool m_started;
    std::string m_address;
};

#endif // NETWORK_H_
