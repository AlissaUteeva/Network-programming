project(support)

add_executable(support_server
    server.cpp
    TcpSocket.cpp
)

add_executable(support_client
    client.cpp
    TcpSocket.cpp
)
