#include <signal.h>

#include <chrono>
#include <iostream>
#include <nlohmann/json.hpp>
#include <thread>

#include "Gstreamer.hpp"
#include "Logger.h"
#include "SocketServer.hpp"
#include "StreamHandler.hpp"

using json = nlohmann::json;

volatile sig_atomic_t should_exit = 0;
void signal_handler(int signal) { should_exit = 1; }

const std::string REMOTE_CAMERA_API_URL = "http://localhost:8080";
const std::string SOCKET_PATH = "/tmp/endpointservice.sock";

int main() {
    std::string service_name = "EndpointService";
    common::Logger::init(service_name, spdlog::level::debug);
    spdlog::set_default_logger(common::Logger::get());

    LOG_INFO("Starting EndpointService");

    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    StreamHandler stream_handler(REMOTE_CAMERA_API_URL);
    SocketServer server(SOCKET_PATH, stream_handler);

    server.serve(&should_exit);

    return 0;
}