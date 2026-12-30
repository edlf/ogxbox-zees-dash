#ifndef FTP_DATA_PORT_H_
#define FTP_DATA_PORT_H_

#include "ftp_protocol.h"
#include "ftp_server.h"

// Where a session's next data connection comes from: the client connects to a
// port of the server (PASV), or the server to the client (PORT)
class FtpDataPort
{
  public:
    explicit FtpDataPort(FtpServer &server);
    ~FtpDataPort();

    // The port, 0 if none is free
    int Listen();
    void UseClient(const FtpAddress &address);
    void Close();
    bool IsReady() const
    {
        return m_listener != INVALID_SOCKET || m_client.port != 0;
    }
    // Waits for the connection, INVALID_SOCKET if there is none. Closes the port.
    SOCKET Open();

  private:
    FtpDataPort(const FtpDataPort &);
    FtpDataPort &operator=(const FtpDataPort &);

    SOCKET Accept();
    SOCKET Connect();

    FtpServer &m_server;
    SOCKET m_listener; // INVALID_SOCKET if it isn't passive
    int m_port;
    FtpAddress m_client; // Port 0 if there is none
};

#endif // FTP_DATA_PORT_H_
