#include "UnixDomainSocketServer.hpp"

#include <errno.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <cstring>
#include <stdexcept>

#include "Logger.h"

namespace common {

UnixDomainSocketServer::UnixDomainSocketServer(const std::string& socket_path)
    : socket_path_(socket_path), server_fd_(-1) {
    server_fd_ = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server_fd_ < 0) throw std::runtime_error("Failed to create socket");

    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    std::strncpy(addr.sun_path, socket_path.c_str(), sizeof(addr.sun_path) - 1);

    unlink(socket_path.c_str());

    if (bind(server_fd_, (sockaddr*)&addr, sizeof(addr)) < 0) {
        close(server_fd_);
        throw std::runtime_error("Failed to bind socket");
    }
    if (listen(server_fd_, 1) < 0) {
        close(server_fd_);
        throw std::runtime_error("Failed to listen on socket");
    }
}

UnixDomainSocketServer::~UnixDomainSocketServer() {
    if (server_fd_ >= 0) {
        close(server_fd_);
    }
    unlink(socket_path_.c_str());
}

void UnixDomainSocketServer::serve(volatile sig_atomic_t* should_exit) {
    LOG_INFO("Server listening on {}", socket_path_);
    while (!*should_exit) {
        // Use poll to check if there's a connection waiting with a timeout
        struct pollfd pfd;
        pfd.fd = server_fd_;
        pfd.events = POLLIN;
        pfd.revents = 0;

        // Poll with 1 second timeout
        int poll_result = poll(&pfd, 1, 1000);

        if (poll_result < 0) {
            if (errno == EINTR) {
                // poll() was interrupted by a signal
                continue;
            }
            LOG_ERROR("Poll error");
            continue;
        }

        if (poll_result == 0) {
            continue;
        }

        int client_fd = accept(server_fd_, nullptr, nullptr);
        if (client_fd < 0) {
            if (errno == EINTR) {
                continue;
            }
            LOG_ERROR("Failed to accept client");
            continue;
        }
        char buffer[4096]{};
        ssize_t n = read(client_fd, buffer, sizeof(buffer) - 1);
        json response_json;
        if (n > 0) {
            buffer[n] = '\0';
            try {
                json req_json = json::parse(buffer);
                LOG_INFO("Received: {}", req_json.dump());
                response_json = handle_json(req_json);
            } catch (const std::exception& e) {
                response_json = json{{"error", "Invalid JSON"}, {"message", e.what()}};
            }
        } else {
            response_json = json{{"error", "No data received"}};
        }
        std::string resp_str = response_json.dump();
        write(client_fd, resp_str.c_str(), resp_str.size());
        close(client_fd);
    }
}

json UnixDomainSocketServer::handle_json(const json& request) {
    // Default: echo the JSON
    return json{{"echo", request}};
}

}  // namespace common