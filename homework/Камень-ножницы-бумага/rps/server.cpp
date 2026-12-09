#include "TcpSocket.hpp"
#include "Game.hpp"

#include <iostream>
#include <optional>
#include <string>

// Ждем от игрока его жест. Если игрок отключился или прислал мусор - nullopt
static std::optional<Gesture> receiveGesture(const TcpClient& player, int number)
{
    std::string msg = player.receiveString(64);
    if (msg.empty())
    {
        std::cerr << "Player " << number << " disconnected" << std::endl;
        return std::nullopt;
    }

    std::optional<Gesture> g = parseGesture(msg);
    if (!g)
    {
        std::cerr << "Player " << number << " sent invalid gesture: " << msg << std::endl;
        player.sendData(std::string("ERROR invalid gesture"));
        return std::nullopt;
    }

    std::cout << "Player " << number << " chose " << toName(*g) << std::endl;
    return g;
}

// Отправляем игроку его состояние и жест соперника, например "WIN S"
static void sendResult(const TcpClient& player, Gesture mine, Gesture other)
{
    std::string msg = toString(judge(mine, other)) + " " + toCode(other);
    player.sendData(msg);
}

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

    std::cout << "Rock-Paper-Scissors server started on " << address << ":" << port << std::endl;

    // Сервер играет партии одну за другой, пока его не закроют
    for (int round = 1; ; ++round)
    {
        std::cout << "\n=== Game #" << round << " ===" << std::endl;

        // Два последовательных подключения
        std::cout << "Waiting for player 1..." << std::endl;
        TcpClient player1 = server.acceptClient();
        if (!player1.isValid())
        {
            std::cerr << "Error accepting player 1" << std::endl;
            continue;
        }
        std::cout << "Player 1 connected" << std::endl;

        std::cout << "Waiting for player 2..." << std::endl;
        TcpClient player2 = server.acceptClient();
        if (!player2.isValid())
        {
            std::cerr << "Error accepting player 2" << std::endl;
            player1.sendData(std::string("ERROR opponent failed to connect"));
            continue;
        }
        std::cout << "Player 2 connected" << std::endl;

        // Ждем выбор от обоих игроков
        std::optional<Gesture> g1 = receiveGesture(player1, 1);
        std::optional<Gesture> g2 = receiveGesture(player2, 2);

        if (!g1 || !g2)
        {
            if (g1) player1.sendData(std::string("ERROR opponent left the game"));
            if (g2) player2.sendData(std::string("ERROR opponent left the game"));
            continue;
        }

        // Определяем победителя и рассылаем состояния
        sendResult(player1, *g1, *g2);
        sendResult(player2, *g2, *g1);

        Outcome o = judge(*g1, *g2);
        if (o == Outcome::Draw)     std::cout << "Result: draw" << std::endl;
        else if (o == Outcome::Win) std::cout << "Result: player 1 wins" << std::endl;
        else                        std::cout << "Result: player 2 wins" << std::endl;

        // Сокеты игроков закрываются автоматически в деструкторах TcpClient
    }
}
