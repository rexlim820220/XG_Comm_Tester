#pragma once
#include <string>
#include <stdexcept>
#include <WinSock2.h>
#include <WS2tcpip.h>
#pragma comment(lib, "ws2_32.lib")

namespace xg {

/// RAII TCP client for Keyence XG-X controllers.
/// WSAStartup/WSACleanup are managed statically (called once per process).
class XgClient {
public:
    /// Open a TCP connection to the controller.
    /// @param ip       Controller IP (e.g., "192.168.0.10")
    /// @param port     Port (default 8500)
    /// @param timeoutMs Receive timeout in milliseconds
    XgClient(const std::string& ip, int port = 8500, int timeoutMs = 5000)
        : sock_(INVALID_SOCKET)
    {
        initWinsock();

        sock_ = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (sock_ == INVALID_SOCKET)
            throw std::runtime_error("socket() failed: " + std::to_string(WSAGetLastError()));

        // Set receive timeout to prevent infinite blocking
        DWORD dwTimeout = static_cast<DWORD>(timeoutMs);
        ::setsockopt(sock_, SOL_SOCKET, SO_RCVTIMEO, (const char*)&dwTimeout, sizeof(dwTimeout));
        ::setsockopt(sock_, SOL_SOCKET, SO_SNDTIMEO, (const char*)&dwTimeout, sizeof(dwTimeout));

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(static_cast<u_short>(port));
        if (::inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) != 1)
            throw std::runtime_error("Invalid IP address: " + ip);

        if (::connect(sock_, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
            int err = WSAGetLastError();
            ::closesocket(sock_);
            sock_ = INVALID_SOCKET;
            throw std::runtime_error("connect() to " + ip + ":" + std::to_string(port)
                                     + " failed: " + std::to_string(err));
        }
    }

    ~XgClient() {
        if (sock_ != INVALID_SOCKET) {
            ::closesocket(sock_);
            sock_ = INVALID_SOCKET;
        }
        shutdownWinsock();
    }

    // Non-copyable
    XgClient(const XgClient&) = delete;
    XgClient& operator=(const XgClient&) = delete;

    // Movable
    XgClient(XgClient&& other) noexcept : sock_(other.sock_) {
        other.sock_ = INVALID_SOCKET;
    }

    /// Send raw bytes. Returns number of bytes sent.
    int send(const char* data, int len) {
        if (sock_ == INVALID_SOCKET)
            throw std::runtime_error("Not connected");
        int n = ::send(sock_, data, len, 0);
        if (n == SOCKET_ERROR)
            throw std::runtime_error("send() failed: " + std::to_string(WSAGetLastError()));
        return n;
    }

    /// Receive data. Returns bytes received; 0 on timeout/disconnect.
    int recv(char* buf, int bufSize) {
        if (sock_ == INVALID_SOCKET)
            throw std::runtime_error("Not connected");
        int n = ::recv(sock_, buf, bufSize, 0);
        if (n == SOCKET_ERROR) {
            int err = WSAGetLastError();
            if (err == WSAETIMEDOUT) return 0;  // timeout is not an error
            throw std::runtime_error("recv() failed: " + std::to_string(err));
        }
        return n;
    }

    bool isConnected() const { return sock_ != INVALID_SOCKET; }

private:
    SOCKET sock_;
    static int wsRefCount_;

    static void initWinsock() {
        if (++wsRefCount_ == 1) {
            if (WSAStartup(MAKEWORD(2, 2), nullptr) != 0)
                throw std::runtime_error("WSAStartup failed");
        }
    }

    static void shutdownWinsock() {
        if (--wsRefCount_ == 0)
            WSACleanup();
    }
};

inline int XgClient::wsRefCount_ = 0;

} // namespace xg
