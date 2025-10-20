#include "VirtualCamera.hpp"

#include "Gstreamer.hpp"
#include "Logger.h"

namespace camera_service {
VirtualCamera::VirtualCamera() : is_streaming_(false), is_initialized_(false) {
    // Create default GStreamer instance
    gstreamer_ = std::make_unique<GStreamer>();

    LOG_INFO("VirtualCamera instance created");
    is_initialized_ = startServer();
}

VirtualCamera::VirtualCamera(std::unique_ptr<GStreamerInterface> gstreamer)
    : gstreamer_(std::move(gstreamer)), is_streaming_(false), is_initialized_(false) {
    if (!gstreamer_) {
        throw std::invalid_argument("GStreamer instance cannot be null");
    }

    LOG_INFO("VirtualCamera instance created with injected GStreamer");
    is_initialized_ = startServer();
}

VirtualCamera::~VirtualCamera() {
    if (is_streaming_) {
        stopStream();
    }
    LOG_INFO("VirtualCamera instance destroyed");
}

bool VirtualCamera::startServer() {
    LOG_INFO("Starting RTSP server on port {}", rtsp_port_);
    return gstreamer_->startRTSPServer(rtsp_port_);
}

std::string VirtualCamera::startStream() {
    LOG_INFO("Starting stream");

    if (is_streaming_) {
        LOG_WARN("Stream is already running");
        return gstreamer_->getStreamingEndpoint();
    }

    if (!is_initialized_) {
        LOG_ERROR("VirtualCamera not initialized");
        return "";
    }

    // Start stream and get URL
    std::string stream_url = gstreamer_->startStream();
    if (stream_url.empty()) {
        LOG_ERROR("Failed to start stream");
        return "";
    }

    is_streaming_ = true;
    LOG_INFO("Stream started successfully at {}", stream_url);
    return stream_url;
}

bool VirtualCamera::stopStream() {
    LOG_INFO("Stopping stream");

    if (!is_streaming_) {
        LOG_WARN("Stream is not running");
        return true;
    }

    gstreamer_->stopStream();
    is_streaming_ = false;
    LOG_INFO("Stream stopped successfully");
    return true;
}

std::string VirtualCamera::getStatus() {
    if (is_streaming_) {
        return "streaming";
    } else if (is_initialized_) {
        return "ready";
    } else {
        return "inactive";
    }
}

}  // namespace camera_service
