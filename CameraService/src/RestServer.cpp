#include "RestServer.hpp"

#include <spdlog/spdlog.h>

#include "Logger.h"

namespace camera_service {

RestServer::RestServer(int port) : port_(port) {
    camera_interface_ = std::make_unique<CameraInterface>();
    setupRoutes();
    LOG_INFO("RestServer initialized on port {}", port_);
}

void RestServer::start() {
    LOG_INFO("Starting RestServer on port {}", port_);
    app_.port(port_).multithreaded().run();
}

void RestServer::stop() {
    LOG_INFO("Stopping RestServer");
    app_.stop();
}

void RestServer::setupRoutes() {
    CROW_ROUTE(app_, "/dev/virtualcamera").methods("POST"_method)([this](const crow::request& req) {
        try {
            json command = json::parse(req.body);
            json result = camera_interface_->handleCommand(command);
            return createJsonResponse(result);
        } catch (const json::parse_error& e) {
            LOG_ERROR("JSON parse error: {}", e.what());
            return createErrorResponse("Invalid JSON in request body", 400);
        } catch (const std::exception& e) {
            LOG_ERROR("Error handling command: {}", e.what());
            return createErrorResponse("Internal server error: " + std::string(e.what()), 500);
        }
    });

    LOG_INFO("REST API routes configured");
}

crow::response RestServer::createErrorResponse(const std::string& message, int code) {
    json error_json = {{"status", "ERROR"}, {"message", message}};

    crow::response res(code);
    res.set_header("Content-Type", "application/json");
    res.write(error_json.dump());
    return res;
}

crow::response RestServer::createJsonResponse(const json& data, int code) {
    crow::response res(code);
    res.set_header("Content-Type", "application/json");
    res.write(data.dump());
    return res;
}

}  // namespace camera_service
