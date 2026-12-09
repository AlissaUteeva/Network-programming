project(http)

add_executable(http_server
    server.cpp
    TcpSocket.cpp
)

# Копируем тестовые файлы рядом с исполняемым файлом сервера,
# ведь корень сайта - это директория исполняемого файла
add_custom_command(TARGET http_server POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/files
            $<TARGET_FILE_DIR:http_server>
)
