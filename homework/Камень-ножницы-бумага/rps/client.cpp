#include "TcpSocket.hpp"
#include "Game.hpp"

#include <iostream>
#include <optional>
#include <sstream>
#include <string>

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

    // Выбираем жест заранее, чтобы сразу после подключения отправить его
    std::optional<Gesture> choice;
    while (!choice)
    {
        std::cout << "Choose your gesture: 1 - Rock, 2 - Paper, 3 - Scissors (or r/p/s):" << std::endl;
        if (!std::getline(std::cin, line)) return 1;

        choice = parseGesture(line);
        if (!choice) std::cout << "Unknown gesture, try again" << std::endl;
    }

    if (!client.connect(address, port))
    {
        std::cerr << "Error connecting to server" << std::endl;
        return 1;
    }

    // При подключении отправляем свой выбор
    client.sendData(std::string(1, toCode(*choice)));
    std::cout << "Connected! You chose " << toName(*choice) << ". Waiting for the opponent..." << std::endl;

    // Ждем ответ от сервера с нашим состоянием
    std::string reply = client.receiveString(64);
    if (reply.empty())
    {
        std::cerr << "Server closed the connection" << std::endl;
        return 1;
    }

    std::istringstream in(reply);
    std::string status, opponent;
    in >> status >> opponent;

    if (status == "ERROR")
    {
        std::cerr << "Server error: " << reply.substr(6) << std::endl;
        return 1;
    }

    std::optional<Gesture> other = parseGesture(opponent);
    if (other) std::cout << "Opponent chose " << toName(*other) << std::endl;

    if (status == "WIN")       std::cout << "You WON!" << std::endl;
    else if (status == "LOSE") std::cout << "You LOST..." << std::endl;
    else if (status == "DRAW") std::cout << "It's a DRAW" << std::endl;
    else                       std::cout << "Unknown reply: " << reply << std::endl;

    return 0;
}
