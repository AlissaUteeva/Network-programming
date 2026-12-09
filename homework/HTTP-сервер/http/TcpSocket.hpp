#pragma once

#include <string>
#include <vector>
#include <cstdint>

class TcpSocket
{
public:
    TcpSocket();
    virtual ~TcpSocket();

    TcpSocket(const TcpSocket&) = delete;
    TcpSocket& operator=(const TcpSocket&) = delete;

    bool isValid() const;

    bool sendData(const std::string& data) const;
    bool sendData(const std::vector<char>& data) const;

    std::string receiveString(size_t maxLen = 1024) const;
    std::vector<char> receiveBytes(size_t maxLen = 1024) const;

    // Таймаут ожидания данных в recv (0 - ждать бесконечно).
    // Нужен HTTP-серверу: браузер может открыть соединение "про запас"
    // и ничего не прислать, а мы обрабатываем клиентов по одному
    bool setReceiveTimeout(unsigned milliseconds) const;

protected:
    explicit TcpSocket(std::uintptr_t rawSock);

    bool connectTo(const std::string& ip, uint16_t port);
    bool bindAndListen(const std::string& ip, uint16_t port, int backlog = 1);
    std::uintptr_t acceptRaw() const;

private:
    std::uintptr_t sock;
};

class TcpClient : private TcpSocket
{
public:
    TcpClient() = default;
    explicit TcpClient(std::uintptr_t rawSock) : TcpSocket(rawSock) {}

    using TcpSocket::isValid;
    using TcpSocket::sendData;
    using TcpSocket::receiveString;
    using TcpSocket::receiveBytes;
    using TcpSocket::setReceiveTimeout;

    bool connect(const std::string& ip, uint16_t port)
    {
        return connectTo(ip, port);
    }
};

class TcpServer : private TcpSocket
{
public:
    TcpServer() = default;

    using TcpSocket::isValid;

    // Очередь побольше: браузер часто открывает несколько соединений сразу
    bool start(const std::string& ip, uint16_t port, int backlog = 16)
    {
        return bindAndListen(ip, port, backlog);
    }

    TcpClient acceptClient() const
    {
        return TcpClient(acceptRaw());
    }
};
