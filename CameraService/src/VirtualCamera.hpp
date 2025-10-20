#pragma once

#include <gst/gst.h>
#include <gst/rtsp-server/rtsp-server.h>
#include <spdlog/spdlog.h>

#include <memory>
#include <nlohmann/json.hpp>
#include <string>

#include "CameraBase.hpp"
#include "GStreamerInterface.hpp"

using json = nlohmann::json;

namespace camera_service {
/**
 * @brief Virtual camera implementation using GStreamer.
 */
class VirtualCamera : public CameraBase {
   public:
    VirtualCamera();
    explicit VirtualCamera(std::unique_ptr<GStreamerInterface> gstreamer);
    ~VirtualCamera();

    /**
     * @brief Start the camera stream.
     * @return The stream URL.
     */
    std::string startStream() override;

    /**
     * @brief Stop the camera stream.
     * @return True if successful.
     */
    bool stopStream() override;

    /**
     * @brief Get the camera status.
     * @return Status string.
     */
    std::string getStatus() override;

   private:
    bool startServer();
    std::unique_ptr<GStreamerInterface> gstreamer_;
    bool is_streaming_;
    bool is_initialized_;
    std::string rtsp_port_ = "8554";
};
}  // namespace camera_service
