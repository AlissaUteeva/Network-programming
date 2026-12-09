// Домашнее задание №5: HTTP-сервер с просмотром текстовых файлов (.txt / .log)
//
// Корень сайта - директория, где лежит исполняемый файл сервера.
// Запрос  GET http://127.0.0.1:8080/homework/file.txt
// отдает файл  <папка_с_сервером>/homework/file.txt
//
//   200 OK         - файл найден, отдаем его содержимое как text/plain
//   404 Not Found  - файла нет (с текстом, какой именно файл не найден)
//   403 Forbidden  - не .txt/.log или попытка выйти за корень через ".."
//   405 / 400      - не GET-запрос / кривой запрос
// На "/" отдаем HTML-страничку со списком всех доступных .txt/.log файлов.

#include "TcpSocket.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

// Вспомогательные функции

// Пути в URL в UTF-8, а std::filesystem на Windows по умолчанию считает
// обычные строки в кодировке ANSI. Поэтому конвертируем явно через u8string
static fs::path pathFromUtf8(const std::string& s)
{
    return fs::path(std::u8string(s.begin(), s.end()));
}

static std::string pathToUtf8(const fs::path& p)
{
    std::u8string u = p.generic_u8string();
    return std::string(u.begin(), u.end());
}

static std::string toLower(std::string s)
{
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

// Разрешены только текстовые файлы
static bool isAllowedExtension(const fs::path& p)
{
    std::string ext = toLower(pathToUtf8(p.extension()));
    return ext == ".txt" || ext == ".log";
}

// Декодирование URL: "%20" -> ' ', "%D1%84" -> байты UTF-8 и т.д.
static std::string urlDecode(const std::string& s)
{
    auto hex = [](char c) -> int
    {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };

    std::string out;
    for (size_t i = 0; i < s.size(); ++i)
    {
        if (s[i] == '%' && i + 2 < s.size() && hex(s[i + 1]) >= 0 && hex(s[i + 2]) >= 0)
        {
            out += static_cast<char>(hex(s[i + 1]) * 16 + hex(s[i + 2]));
            i += 2;
        }
        else
        {
            out += s[i];
        }
    }
    return out;
}

static std::string htmlEscape(const std::string& s)
{
    std::string out;
    for (char c : s)
    {
        switch (c)
        {
        case '&': out += "&amp;";  break;
        case '<': out += "&lt;";   break;
        case '>': out += "&gt;";   break;
        case '"': out += "&quot;"; break;
        default:  out += c;
        }
    }
    return out;
}

// Директория исполняемого файла по argv[0]
static fs::path executableDir(const char* argv0)
{
    std::error_code ec;
    fs::path exe = fs::weakly_canonical(fs::absolute(argv0, ec), ec);
    if (ec || exe.empty()) return fs::current_path();
    return exe.parent_path();
}

// HTTP

struct Response
{
    int code = 200;
    std::string status = "OK";
    std::string contentType = "text/plain; charset=utf-8";
    std::string body;
};

static Response makeError(int code, const std::string& status, const std::string& text)
{
    Response r;
    r.code = code;
    r.status = status;
    r.body = std::to_string(code) + " " + status + "\n\n" + text + "\n";
    return r;
}

static std::string serialize(const Response& r)
{
    std::ostringstream out;
    out << "HTTP/1.1 " << r.code << " " << r.status << "\r\n"
        << "Content-Type: " << r.contentType << "\r\n"
        << "Content-Length: " << r.body.size() << "\r\n"
        << "Connection: close\r\n"
        << "\r\n"
        << r.body;
    return out.str();
}

// Читаем запрос, пока не встретим конец заголовков "\r\n\r\n"
static std::string receiveRequest(const TcpClient& client)
{
    const size_t maxSize = 16 * 1024;
    std::string request;

    while (request.find("\r\n\r\n") == std::string::npos && request.size() < maxSize)
    {
        std::string chunk = client.receiveString(4096);
        if (chunk.empty()) break; // клиент закрыл соединение или истек таймаут
        request += chunk;
    }
    return request;
}

// Страница со списком всех .txt/.log файлов в корне (рекурсивно)
static Response makeIndex(const fs::path& root)
{
    std::vector<std::string> files;
    std::error_code ec;
    for (auto it = fs::recursive_directory_iterator(root, fs::directory_options::skip_permission_denied, ec);
         !ec && it != fs::recursive_directory_iterator(); it.increment(ec))
    {
        if (it->is_regular_file(ec) && isAllowedExtension(it->path()))
            files.push_back(pathToUtf8(fs::relative(it->path(), root, ec)));
    }
    std::sort(files.begin(), files.end());

    std::ostringstream html;
    html << "<!DOCTYPE html><html><head><meta charset=\"utf-8\"><title>Text files</title></head><body>"
         << "<h1>Text files (.txt / .log)</h1>";
    if (files.empty())
    {
        html << "<p>No files found</p>";
    }
    else
    {
        html << "<ul>";
        for (const std::string& f : files)
            html << "<li><a href=\"/" << htmlEscape(f) << "\">" << htmlEscape(f) << "</a></li>";
        html << "</ul>";
    }
    html << "</body></html>";

    Response r;
    r.contentType = "text/html; charset=utf-8";
    r.body = html.str();
    return r;
}

// Главная логика: по пути из URL решаем, что ответить
static Response handlePath(const fs::path& root, const std::string& rawTarget)
{
    // Отрезаем query-строку (?a=b) и якорь (#...)
    std::string target = rawTarget.substr(0, rawTarget.find_first_of("?#"));
    std::string urlPath = urlDecode(target);

    if (urlPath.empty() || urlPath[0] != '/')
        return makeError(400, "Bad Request", "Path must start with '/'");

    if (urlPath == "/")
        return makeIndex(root);

    // Склеиваем путь к файлу: корень + путь из URL без ведущего '/'
    fs::path relative = pathFromUtf8(urlPath.substr(1));
    std::error_code ec;
    fs::path full = fs::weakly_canonical(root / relative, ec);

    // Защита: путь не должен выходить за пределы корня (например "/../../etc/passwd")
    fs::path inside = full.lexically_relative(root);
    if (ec || relative.is_absolute() || relative.has_root_name() ||
        inside.empty() || *inside.begin() == "..")
    {
        return makeError(403, "Forbidden", "Access outside of the server directory is forbidden");
    }

    if (!isAllowedExtension(full))
        return makeError(403, "Forbidden", "Only .txt and .log files can be viewed: " + urlPath);

    if (!fs::is_regular_file(full, ec))
        return makeError(404, "Not Found", "File " + urlPath + " not found on this server");

    std::ifstream file(full, std::ios::binary);
    if (!file)
        return makeError(404, "Not Found", "File " + urlPath + " can't be opened");

    Response r;
    r.body.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    return r;
}

static Response handleRequest(const fs::path& root, const std::string& request, std::string& requestLine)
{
    requestLine = request.substr(0, request.find("\r\n"));

    std::istringstream in(requestLine);
    std::string method, target, version;
    if (!(in >> method >> target >> version) || version.rfind("HTTP/", 0) != 0)
        return makeError(400, "Bad Request", "Malformed request line");

    if (method != "GET")
        return makeError(405, "Method Not Allowed", "Only GET is supported");

    return handlePath(root, target);
}

// main

int main(int argc, char* argv[])
{
    std::string address = "127.0.0.1";
    uint16_t port = 8080;

    const fs::path root = executableDir(argc > 0 ? argv[0] : "");

    TcpServer server;
    if (!server.start(address, port))
    {
        std::cerr << "Error starting server" << std::endl;
        return 1;
    }

    std::cout << "HTTP server started on http://" << address << ":" << port << "/" << std::endl;
    std::cout << "Root directory: " << pathToUtf8(root) << "\n" << std::endl;

    // Обрабатываем клиентов по одному, пока сервер не закроют
    while (true)
    {
        TcpClient client = server.acceptClient();
        if (!client.isValid()) continue;

        client.setReceiveTimeout(3000);

        std::string request = receiveRequest(client);
        if (request.empty()) continue; // пустое "запасное" соединение браузера

        std::string requestLine;
        Response response = handleRequest(root, request, requestLine);
        client.sendData(serialize(response));

        std::cout << requestLine << "  ->  " << response.code << " " << response.status << std::endl;
    }
}
