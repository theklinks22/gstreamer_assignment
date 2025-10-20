#include "SocketServer.hpp"

#include "Logger.h"

SocketServer::SocketServer(const std::string& socket_path, StreamHandler& stream_handler)
    : common::UnixDomainSocketServer(socket_path), stream_handler_(stream_handler) {}

json SocketServer::handle_json(const json& request) {
    LOG_INFO("Received JSON request: {}", request.dump());

    return stream_handler_.handleCommand(request);
}