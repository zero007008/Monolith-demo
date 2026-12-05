#include <arpa/inet.h>
#include <algorithm>
#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

namespace {
constexpr std::size_t MAX_REQUEST = 16384;

bool sendAll(int fd, const char* data, std::size_t size) {
    while (size > 0) {
        const ssize_t sent = send(fd, data, size, 0);
        if (sent <= 0) return false;
        data += sent;
        size -= static_cast<std::size_t>(sent);
    }
    return true;
}

void respond(int fd, const std::string& status, const std::string& type,
             const std::string& body, const std::string& extra = "") {
    std::ostringstream headers;
    headers << "HTTP/1.1 " << status << "\r\n"
            << "Content-Type: " << type << "\r\n"
            << "Content-Length: " << body.size() << "\r\n"
            << "Cache-Control: no-store\r\n"
            << "X-Content-Type-Options: nosniff\r\n"
            << "X-Frame-Options: SAMEORIGIN\r\n"
            << "Connection: close\r\n"
            << extra << "\r\n";
    const std::string headerText = headers.str();
    sendAll(fd, headerText.data(), headerText.size());
    sendAll(fd, body.data(), body.size());
}

void serveClient(int client) {
    timeval timeout{5, 0};
    setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

    std::vector<char> buffer(MAX_REQUEST + 1, 0);
    const ssize_t received = recv(client, buffer.data(), MAX_REQUEST, 0);
    if (received <= 0) {
        close(client);
        return;
    }

    std::istringstream request(std::string(buffer.data(), static_cast<std::size_t>(received)));
    std::string method, path, version;
    request >> method >> path >> version;

    if (method != "GET" && method != "HEAD") {
        respond(client, "405 Method Not Allowed", "application/json; charset=utf-8",
                "{\"ok\":false,\"error\":\"Only GET and HEAD are supported\"}",
                "Allow: GET, HEAD\r\n");
        close(client);
        return;
    }

    if (path == "/api/health") {
        const std::string body = "{\"ok\":true,\"service\":\"MONOLITH C++ Server\",\"language\":\"C++17\"}";
        respond(client, "200 OK", "application/json; charset=utf-8", method == "HEAD" ? "" : body);
        close(client);
        return;
    }

    if (path == "/api/info") {
        const std::string body = "{\"name\":\"MONOLITH\",\"runtime\":\"C++17\",\"status\":\"running\"}";
        respond(client, "200 OK", "application/json; charset=utf-8", method == "HEAD" ? "" : body);
        close(client);
        return;
    }

    if (path == "/" || path == "/index.html" || path.find('.') == std::string::npos) {
        std::ifstream file("/app/index.html", std::ios::binary);
        if (!file) {
            respond(client, "500 Internal Server Error", "text/plain; charset=utf-8",
                    "MONOLITH frontend file is missing.");
            close(client);
            return;
        }
        if (method == "HEAD") {
            file.seekg(0, std::ios::end);
            const auto length = file.tellg();
            std::ostringstream headers;
            headers << "HTTP/1.1 200 OK\r\n"
                    << "Content-Type: text/html; charset=utf-8\r\n"
                    << "Content-Length: " << length << "\r\n"
                    << "Connection: close\r\n\r\n";
            const auto headerText = headers.str();
            sendAll(client, headerText.data(), headerText.size());
        } else {
            std::ostringstream body;
            body << file.rdbuf();
            respond(client, "200 OK", "text/html; charset=utf-8", body.str());
        }
        close(client);
        return;
    }

    respond(client, "404 Not Found", "application/json; charset=utf-8",
            "{\"ok\":false,\"error\":\"Not found\"}");
    close(client);
}
}

int main() {
    std::signal(SIGPIPE, SIG_IGN);
    const char* portEnv = std::getenv("PORT");
    const int port = portEnv ? std::max(1, std::min(65535, std::atoi(portEnv))) : 80;

    const int server = socket(AF_INET, SOCK_STREAM, 0);
    if (server < 0) {
        std::cerr << "socket() failed\n";
        return 1;
    }

    int reuse = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(static_cast<std::uint16_t>(port));

    if (bind(server, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        std::cerr << "bind() failed on port " << port << "\n";
        close(server);
        return 1;
    }
    if (listen(server, 128) < 0) {
        std::cerr << "listen() failed\n";
        close(server);
        return 1;
    }

    std::cout << "MONOLITH C++ server listening on port " << port << std::endl;
    while (true) {
        sockaddr_in clientAddress{};
        socklen_t clientLength = sizeof(clientAddress);
        const int client = accept(server, reinterpret_cast<sockaddr*>(&clientAddress), &clientLength);
        if (client < 0) continue;
        std::thread(serveClient, client).detach();
    }

    close(server);
    return 0;
}
