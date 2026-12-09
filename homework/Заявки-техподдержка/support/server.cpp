#include "TcpSocket.hpp"
#include "Ticket.hpp"

#include <fstream>
#include <iomanip>
#include <optional>
#include <iostream>
#include <ostream>
#include <string>

// TCP - это поток, пакет может прийти кусками. Читаем ровно n байт
static bool receiveExact(const TcpClient& client, std::size_t n, std::vector<char>& out)
{
    out.clear();
    while (out.size() < n)
    {
        std::vector<char> chunk = client.receiveBytes(n - out.size());
        if (chunk.empty()) return false; // соединение закрыто или ошибка
        out.insert(out.end(), chunk.begin(), chunk.end());
    }
    return true;
}

// Принимаем один пакет: заголовок длины + полезная нагрузка
static std::optional<Ticket> receiveTicket(const TcpClient& client)
{
    const std::uint32_t maxPayload = 1024 * 1024; // защита от мусора: не больше 1 МБ

    std::vector<char> header;
    if (!receiveExact(client, 4, header)) return std::nullopt;

    std::uint32_t len = 0;
    Reader(header).readU32(len);
    if (len == 0 || len > maxPayload) return std::nullopt;

    std::vector<char> payload;
    if (!receiveExact(client, len, payload)) return std::nullopt;

    return deserialize(payload);
}

// Красивый вывод заявки в любой поток: консоль или файл
static void printTicket(std::ostream& out, const Ticket& t, int number)
{
    out << "---------------- Ticket #" << number << " ----------------\n"
        << "Name:        " << t.name << "\n"
        << "Description: " << t.description << "\n"
        << "Priority:    " << toString(t.priority) << "\n"
        << "Time:        " << std::fixed << std::setprecision(2) << t.hours << " h\n"
        << "--------------------------------------------\n"
        << std::endl;
}

int main()
{
    std::string address = "127.0.0.1";
    uint16_t port = 12345;
    const std::string logFile = "tickets.txt";

    TcpServer server;
    if (!server.start(address, port))
    {
        std::cerr << "Error starting server" << std::endl;
        return 1;
    }

    std::cout << "Support server started on " << address << ":" << port << std::endl;
    std::cout << "Tickets are also saved to " << logFile << "\n" << std::endl;

    // Обрабатываем клиентов по одному, пока сервер не закроют
    for (int number = 1; ; )
    {
        TcpClient client = server.acceptClient();
        if (!client.isValid())
        {
            std::cerr << "Error accepting client" << std::endl;
            continue;
        }

        std::optional<Ticket> ticket = receiveTicket(client);
        if (!ticket)
        {
            std::cerr << "Received broken ticket or client disconnected" << std::endl;
            client.sendData(std::string("ERROR: broken ticket"));
            continue;
        }

        // Вывод в консоль
        printTicket(std::cout, *ticket, number);

        // Дополнительно: дописываем в файл
        std::ofstream file(logFile, std::ios::app);
        if (file) printTicket(file, *ticket, number);
        else      std::cerr << "Can't open " << logFile << " for writing" << std::endl;

        client.sendData("Ticket #" + std::to_string(number) + " accepted, thank you!");
        ++number;
    }
}
