project(rps)

add_executable(rps_server
    server.cpp
    TcpSocket.cpp
)

add_executable(rps_client
    client.cpp
    TcpSocket.cpp
)
