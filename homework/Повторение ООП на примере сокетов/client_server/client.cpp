#include "TcpSocket.hpp"
#include <iostream>
#include <string>

int main()
{
    TcpClient client;
    if (!client.isValid())
    {
        std::cerr << "Error creating socket" << std::endl;
        return 1;
    }

    std::cout << "Enter IP-address to connect to [xxx.xxx.xxx.xxx:ppppp]:" << std::endl;
    std::string line;
    std::getline(std::cin, line);

    std::string address;
    uint16_t port = 0;
    try
    {
        size_t colon = line.find(':');
        if (colon == std::string::npos) throw std::exception{};

        address = line.substr(0, colon);
        port = static_cast<uint16_t>(std::stoi(line.substr(colon + 1)));
    }
    catch (const std::exception&)
    {
        std::cerr << "Error occured: wrong IP address format" << std::endl;
        return 1;
    }

    if (!client.connect(address, port))
    {
        std::cerr << "Error connecting to server" << std::endl;
        return 1;
    }

    std::cout << "Connected, start writing messages!" << std::endl;

    while (true)
    {
        std::getline(std::cin, line);
        if (line == ".exit" || std::cin.eof()) break;

        client.sendData(line);
    }

    return 0;
}
