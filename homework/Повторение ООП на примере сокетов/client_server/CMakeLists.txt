project(client_server)

add_executable(server
    server.cpp
    TcpSocket.cpp
)

add_executable(client
    client.cpp
    TcpSocket.cpp
)