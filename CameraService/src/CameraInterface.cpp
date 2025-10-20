#include "CameraInterface.hpp"

#include "Logger.h"

namespace camera_service {

enum class CommandType { INIT, START_STREAM, STOP_STREAM, STATUS, UNKNOWN };

CommandType getCommandType(const std::string& command) {
    static const std::unordered_map<std::string, CommandType> commandMap = {
        {"init", CommandType::INIT},
        {"status", CommandType::STATUS},
        {"start_stream", CommandType::START_STREAM},
        {"stop_stream", CommandType::STOP_STREAM}};

    auto it = commandMap.find(command);
    return (it != commandMap.end()) ? it->second : CommandType::UNKNOWN;
}

CameraInterface::CameraInterface() : virtual_camera_(nullptr) {
    camera_factory_ = [this]() { return std::make_unique<VirtualCamera>(); };

    LOG_INFO("CameraInterface created - REST API ready");
}

CameraInterface::CameraInterface(std::function<std::unique_ptr<VirtualCamera>()> cameraFactory)
    : virtual_camera_(nullptr), camera_factory_(cameraFactory) {
    if (!camera_factory_) {
        throw std::invalid_argument("Camera factory cannot be null");
    }
    LOG_INFO("CameraInterface created with custom factory - REST API ready");
}

json CameraInterface::handleCommand(const json& request) {
    LOG_DEBUG("REST API: Request received: {}", request.dump());

    try {
        if (request.contains("command")) {
            std::string command = request["command"];

            switch (getCommandType(command)) {
                case CommandType::INIT: {
                    return initCamera();
                }
                case CommandType::START_STREAM: {
                    if (!hasActiveCamera()) {
                        return json{{"status", "ERROR"}, {"message", "Camera not initialized"}};
                    }
                    auto stream_url = virtual_camera_->startStream();
                    return json{{"status", stream_url.empty() ? "ERROR" : "OK"},
                                {"message", stream_url.empty() ? "Failed to start stream"
                                                               : "Streaming started"},
                                {"stream_url", stream_url}};
                }
                case CommandType::STOP_STREAM: {
                    if (!hasActiveCamera()) {
                        return json{{"status", "ERROR"}, {"message", "Camera not initialized"}};
                    }
                    bool success = virtual_camera_->stopStream();
                    return json{
                        {"status", success ? "OK" : "ERROR"},
                        {"message", success ? "Streaming stopped" : "Failed to stop stream"}};
                }
                case CommandType::STATUS: {
                    return getStatusCheck();
                }
                case CommandType::UNKNOWN:
                default:
                    return json{{"status", "ERROR"}, {"message", "Unknown command: " + command}};
            }
        } else {
            return json{{"status", "ERROR"}, {"message", "Command must contain 'command' field"}};
        }
    } catch (const std::exception& e) {
        LOG_ERROR("Error handling request: {}", e.what());
        return json{
            {"status", "ERROR"}, {"message", "Error processing request"}, {"error", e.what()}};
    }
}

json CameraInterface::initCamera() {
    LOG_INFO("REST API: Initialize camera request received");

    if (virtual_camera_) {
        LOG_INFO("VirtualCamera instance already exists");
        return json{
            {"status", "OK"}, {"message", "Camera initialized"}, {"camera_status", "active"}};
    }

    try {
        virtual_camera_ = camera_factory_();
        LOG_INFO("VirtualCamera instance created successfully");

        return json{
            {"status", "OK"}, {"message", "Camera initialized"}, {"camera_status", "active"}};
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to create VirtualCamera: {}", e.what());
        return json{
            {"status", "ERROR"}, {"message", "Failed to initialize camera"}, {"error", e.what()}};
    }
}

json CameraInterface::getStatusCheck() {
    LOG_INFO("REST API: Status check requested");

    if (!hasActiveCamera()) {
        return json{
            {"status", "OK"},
            {"camera_status", "inactive"},
            {"streaming", "false"},
        };
    }

    std::string camera_status = virtual_camera_->getStatus();
    bool is_streaming = (camera_status == "streaming");

    return json{
        {"status", "OK"},
        {"camera_status", "active"},
        {"streaming", is_streaming ? "true" : "false"},
    };
}

bool CameraInterface::hasActiveCamera() const { return virtual_camera_ != nullptr; }
}  // namespace camera_service
