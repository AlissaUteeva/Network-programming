cmake_minimum_required(VERSION 3.12)

# Домашнее задание №5: HTTP-сервер с просмотром текстовых файлов
project(http_file_server CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)

include_directories(AFTER
    ${CMAKE_SOURCE_DIR}/include
)

if (WIN32)
add_compile_options(/W4 /permissive- /WX)
else()
add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

add_subdirectory(http)
