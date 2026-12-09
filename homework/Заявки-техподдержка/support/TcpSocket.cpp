#include "TcpSocket.hpp"
#include <iostream>
#include <network_common.hpp>

namespace {
    int initWinSock()
    {
        Startup();
        return 0;
    }
}

TcpSocket::TcpSocket()
{
    initWinSock();
    sock = static_cast<std::uintptr_t>(socket(AF_INET, SOCK_STREAM, 0));
}

TcpSocket::TcpSocket(std::uintptr_t rawSock) : sock(rawSock)
{
    initWinSock();
}

TcpSocket::~TcpSocket()
{
    if (isValid())
    {
        close(static_cast<socket_t>(sock));
    }
    Cleanup();
}

bool TcpSocket::isValid() const
{
    return static_cast<socket_t>(sock) != INVALID_SOCKET;
}

bool TcpSocket::connectTo(const std::string& ip, uint16_t port)
{
    if (!isValid()) return false;

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    inet_pton(AF_INET, ip.c_str(), &addr.sin_addr);

    int rv = connect(static_cast<socket_t>(sock), reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
    return rv != -1;
}

bool TcpSocket::bindAndListen(const std::string& ip, uint16_t port, int backlog)
{
    if (!isValid()) return false;

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    inet_pton(AF_INET, ip.c_str(), &addr.sin_addr);

    if (bind(static_cast<socket_t>(sock), reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == -1)
    {
        return false;
    }

    return listen(static_cast<socket_t>(sock), backlog) != -1;
}

std::uintptr_t TcpSocket::acceptRaw() const
{
    socket_t client = accept(static_cast<socket_t>(sock), nullptr, nullptr);
    return static_cast<std::uintptr_t>(client);
}

bool TcpSocket::sendData(const std::string& data) const
{
    if (!isValid()) return false;
    return send(static_cast<socket_t>(sock), data.c_str(), static_cast<netsize_t>(data.size()), 0) != -1;
}

bool TcpSocket::sendData(const std::vector<char>& data) const
{
    if (!isValid()) return false;
    return send(static_cast<socket_t>(sock), data.data(), static_cast<netsize_t>(data.size()), 0) != -1;
}

std::string TcpSocket::receiveString(size_t maxLen) const
{
    std::vector<char> buf = receiveBytes(maxLen);
    return std::string(buf.begin(), buf.end());
}

std::vector<char> TcpSocket::receiveBytes(size_t maxLen) const
{
    if (!isValid()) return {};

    std::vector<char> data(maxLen);
    ssize_t bytes = recv(static_cast<socket_t>(sock), data.data(), static_cast<netsize_t>(data.size()), 0);
    if (bytes <= 0) return {};

    data.resize(bytes);
    return data;
}
