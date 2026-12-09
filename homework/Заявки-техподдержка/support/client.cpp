#include "TcpSocket.hpp"
#include "Ticket.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

// Спрашиваем непустую строку
static std::string askLine(const std::string& prompt)
{
    std::string line;
    while (true)
    {
        std::cout << prompt;
        if (!std::getline(std::cin, line)) std::exit(1);
        if (!line.empty()) return line;
        std::cout << "Field can't be empty, try again" << std::endl;
    }
}

static Priority askPriority()
{
    while (true)
    {
        std::string line = askLine("Priority (1 - Low, 2 - Medium, 3 - High, 4 - Critical): ");
        if (line == "1") return Priority::Low;
        if (line == "2") return Priority::Medium;
        if (line == "3") return Priority::High;
        if (line == "4") return Priority::Critical;
        std::cout << "Enter a number from 1 to 4" << std::endl;
    }
}

static double askHours()
{
    while (true)
    {
        std::string line = askLine("Time to resolve (hours, e.g. 2.5): ");
        for (char& c : line) if (c == ',') c = '.'; // разрешаем и запятую

        try
        {
            size_t used = 0;
            double h = std::stod(line, &used);
            if (used == line.size() && std::isfinite(h) && h >= 0) return h;
        }
        catch (const std::exception&) {}

        std::cout << "Enter a non-negative real number" << std::endl;
    }
}

int main()
{
    TcpClient client;
    if (!client.isValid())
    {
        std::cerr << "Error creating socket" << std::endl;
        return 1;
    }

    std::cout << "Enter IP-address to connect to [xxx.xxx.xxx.xxx:ppppp] (empty = 127.0.0.1:12345):" << std::endl;
    std::string line;
    std::getline(std::cin, line);
    if (line.empty()) line = "127.0.0.1:12345";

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

    // Собираем данные заявки
    std::cout << "\n=== New support ticket ===" << std::endl;
    Ticket ticket;
    ticket.name = askLine("Your name: ");
    ticket.description = askLine("Problem description: ");
    ticket.priority = askPriority();
    ticket.hours = askHours();

    if (!client.connect(address, port))
    {
        std::cerr << "Error connecting to server" << std::endl;
        return 1;
    }

    // Сериализуем и отправляем
    std::vector<char> packet = makePacket(ticket);
    if (!client.sendData(packet))
    {
        std::cerr << "Error sending ticket" << std::endl;
        return 1;
    }
    std::cout << "Ticket sent (" << packet.size() << " bytes), waiting for confirmation..." << std::endl;

    std::string reply = client.receiveString(256);
    if (reply.empty())
    {
        std::cerr << "Server closed the connection" << std::endl;
        return 1;
    }
    std::cout << "Server: " << reply << std::endl;

    return 0;
}
