#include <signal.h>

#include <chrono>
#include <iostream>
#include <thread>

#include "Logger.h"
#include "RestServer.hpp"
#include "VirtualCamera.hpp"

using json = nlohmann::json;

volatile sig_atomic_t should_exit = 0;
void signal_handler(int signal) { should_exit = 1; }

int main() {
    std::string service_name = "CameraService";
    common::Logger::init(service_name, spdlog::level::debug);
    spdlog::set_default_logger(common::Logger::get());

    LOG_INFO("Starting CameraService with REST API and VirtualCamera");

    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    try {
        auto restServer = std::make_unique<camera_service::RestServer>(8080);

        LOG_INFO("REST API Server starting on port 8080");
        restServer->start();

    } catch (const std::exception& e) {
        LOG_ERROR("Error in main: {}", e.what());
        return 1;
    }

    LOG_INFO("CameraService REST API server stopped");
    return 0;
}
