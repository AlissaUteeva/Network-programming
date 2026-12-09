#include "TcpSocket.hpp"
#include <iostream>
#include <string>

int main()
{
    std::string address = "127.0.0.1";
    uint16_t port = 12345;

    TcpServer server;
    if (!server.start(address, port))
    {
        std::cerr << "Error starting server" << std::endl;
        return 1;
    }

    std::cout << "Started listening connections on " << address << ":" << port << std::endl;

    TcpClient client = server.acceptClient();
    if (!client.isValid())
    {
        std::cerr << "Error accepting client" << std::endl;
        return 1;
    }

    while (true)
    {
        std::string msg = client.receiveString(64);
        if (msg.empty()) break;

        std::cout << msg << std::endl;
    }

    return 0;
}
