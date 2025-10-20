#include "StreamHandler.hpp"

#include "Logger.h"

using namespace endpoint_service;

const std::string REMOTE_COMMAND_ENDPOINT = "/dev/virtualcamera";

StreamHandler::StreamHandler(const std::string& cameraApiUrl) : cameraApiUrl_(cameraApiUrl) {
    gstreamer_ = std::make_unique<GStreamer>();
    httpClient_ = std::make_unique<common::HttpClient>();

    LOG_INFO("StreamHandler initialized with API URL: {}", cameraApiUrl);

    gstreamer_->setStopCallback([this]() {
        LOG_INFO("GStreamer stop callback triggered");
        stopVideo();
    });
}

StreamHandler::StreamHandler(const std::string& cameraApiUrl,
                             std::unique_ptr<GStreamerInterface> gstreamer,
                             std::unique_ptr<common::HttpClientInterface> httpClient)
    : cameraApiUrl_(cameraApiUrl),
      gstreamer_(std::move(gstreamer)),
      httpClient_(std::move(httpClient)) {
    if (!gstreamer_) {
        throw std::invalid_argument("GStreamer instance cannot be null");
    }
    if (!httpClient_) {
        throw std::invalid_argument("HttpClient instance cannot be null");
    }

    LOG_INFO("StreamHandler initialized with API URL: {}", cameraApiUrl_);

    gstreamer_->setStopCallback([this]() {
        LOG_INFO("GStreamer stop callback triggered");
        stopVideo();
    });
}

StreamHandler::~StreamHandler() { LOG_INFO("StreamHandler destroyed"); }

json StreamHandler::handleCommand(const json& command) {
    LOG_INFO("Handling command: {}", command.dump());

    if (command.contains("command")) {
        std::string action = command["command"].get<std::string>();
        if (action == "init") {
            return initializeRemoteCamera();
        } else if (action == "play") {
            return streamVideo();
        } else if (action == "stop") {
            return stopVideo();
        } else if (action == "enable") {
            auto streamUrl = enableCameraStream();
            if (streamUrl.empty()) {
                return getErrorResponse("Failed to enable camera stream");
            }
            return getSuccessResponse("Camera stream enabled at " + streamUrl);
        } else if (action == "disable") {
            return disableCameraStream();
        } else if (action == "status") {
            json status = getCameraStatus();
            LOG_INFO("Camera status: {}", status.dump());
            return getSuccessResponse("Camera status: " + status.dump());
        }
    }

    LOG_ERROR("Unknown command: {}", command.dump());
    return getErrorResponse("Unknown command");
}

json StreamHandler::streamVideo() {
    LOG_INFO("Starting remote camera stream");
    json status = getCameraStatus();

    bool isActive = cameraIsActive(status);
    bool isStreaming = cameraIsStreaming(status);

    if (!isActive) {
        LOG_ERROR("Camera is not active");
        return getErrorResponse("Camera is not active");
    }

    if (!isStreaming) {
        LOG_ERROR("Remote Camera is not streaming");
        return getErrorResponse("Camera is not streaming");
    }

    std::string streamUri = enableCameraStream();
    if (streamUri.empty()) {
        LOG_ERROR("Failed to enable camera stream");
        return getErrorResponse("Failed to enable camera stream");
    }

    LOG_INFO("Starting camera stream");
    if (!gstreamer_->playVideo(streamUri)) {
        LOG_ERROR("Failed to start video stream with GStreamer");
        return getErrorResponse("Failed to start video stream");
    }

    // Wait a short time to give GStreamer time to start streaming or fail
    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    if (!gstreamer_->isStreaming()) {
        LOG_ERROR("GStreamer is not streaming after starting");
        return getErrorResponse("GStreamer is not streaming");
    }

    LOG_INFO("Video stream started successfully");
    return getSuccessResponse("Video is playing");
}

json StreamHandler::stopVideo() {
    LOG_INFO("Stopping stream from remote camera");

    if (!gstreamer_->stopVideo()) {
        return getErrorResponse("Failed to stop video stream");
    }
    return getSuccessResponse("Video stream stopped successfully");
}

json StreamHandler::initializeRemoteCamera() {
    LOG_INFO("Initializing remote camera");
    json payload = {{"command", "init"}};
    std::string postEndpoint = cameraApiUrl_ + REMOTE_COMMAND_ENDPOINT;
    LOG_DEBUG("POST endpoint: {}", postEndpoint);

    try {
        json response = httpClient_->postRequest(postEndpoint, payload);
        if (responseOk(response)) {
            LOG_INFO("Remote camera initialized successfully");
            return getSuccessResponse("Remote camera initialized");
        } else {
            LOG_ERROR("Failed to initialize remote camera: {}", response.dump());
        }
    } catch (const std::exception& e) {
        LOG_ERROR("Error initializing remote camera: {}", e.what());
        return getErrorResponse("Camera initialization error: " + std::string(e.what()));
    }

    return getErrorResponse("Failed to initialize remote camera");
}

bool StreamHandler::responseOk(const json response) {
    return response.contains("status") && response["status"].get<std::string>() == "OK";
}

json StreamHandler::getCameraStatus() {
    LOG_INFO("Getting camera status");
    json payload = {{"command", "status"}};
    std::string postEndpoint = cameraApiUrl_ + REMOTE_COMMAND_ENDPOINT;
    LOG_DEBUG("POST endpoint: {}", postEndpoint);

    try {
        json response = httpClient_->postRequest(postEndpoint, payload);
        if (responseOk(response)) {
            // Return the full status information as JSON
            json statusInfo;
            if (response.contains("camera_status")) {
                statusInfo["camera_status"] = response["camera_status"];
            }
            if (response.contains("streaming")) {
                statusInfo["streaming"] = response["streaming"];
            }
            return statusInfo;
        }
    } catch (const std::exception& e) {
        LOG_ERROR("Error getting camera status: {}", e.what());
    }
    return json{{"camera_status", "error"}, {"streaming", "false"}};
}

bool StreamHandler::cameraIsActive(json payload) {
    LOG_INFO("Checking if camera is active");
    if (payload.contains("camera_status")) {
        std::string status = payload["camera_status"].get<std::string>();
        return status == "active";
    }
    LOG_DEBUG("Camera status not found in payload: {}", payload.dump());
    return false;
}

bool StreamHandler::cameraIsStreaming(json payload) {
    LOG_INFO("Checking if camera is streaming");
    if (payload.contains("streaming")) {
        std::string streamingStatus = payload["streaming"].get<std::string>();
        return streamingStatus == "true";
    }

    LOG_DEBUG("Camera streaming status not found in payload: {}", payload.dump());
    return false;
}

std::string StreamHandler::enableCameraStream() {
    LOG_INFO("Enabling camera stream");
    json payload = {{"command", "start_stream"}};
    std::string postEndpoint = cameraApiUrl_ + REMOTE_COMMAND_ENDPOINT;
    LOG_DEBUG("POST endpoint: {}", postEndpoint);

    try {
        json response = httpClient_->postRequest(postEndpoint, payload);
        if (!responseOk(response)) {
            LOG_ERROR("Failed to enable camera stream: {}", response.dump());
            return "";
        }

        if (!response.contains("stream_url")) {
            LOG_ERROR("No stream URL provided in response");
            LOG_DEBUG("Response: {}", response.dump());
            return "";
        }

        std::string streamUrl = response["stream_url"].get<std::string>();
        LOG_INFO("Camera stream enabled with URL: {}", streamUrl);
        return streamUrl;
    } catch (const std::exception& e) {
        LOG_ERROR("Error enabling camera stream: {}", e.what());
    }

    return "";
}

json StreamHandler::disableCameraStream() {
    LOG_INFO("Disabling camera stream");
    json payload = {{"command", "stop_stream"}};
    std::string postEndpoint = cameraApiUrl_ + REMOTE_COMMAND_ENDPOINT;
    LOG_DEBUG("POST endpoint: {}", postEndpoint);

    try {
        json response = httpClient_->postRequest(postEndpoint, payload);
        if (!responseOk(response)) {
            LOG_ERROR("Failed to disable camera stream: {}", response.dump());
            return getErrorResponse("Failed to disable camera stream");
        }

        LOG_INFO("Camera stream disabled successfully");
        return getSuccessResponse("Camera stream disabled successfully");
    } catch (const std::exception& e) {
        LOG_ERROR("Error disabling camera stream: {}", e.what());
        return getErrorResponse("Error disabling camera stream: " + std::string(e.what()));
    }

    return getErrorResponse("Error disabling camera stream");
}

json StreamHandler::getErrorResponse(const std::string& message) { return {{"error", message}}; }

json StreamHandler::getSuccessResponse(const std::string& message) {
    return {{"success", message}};
}