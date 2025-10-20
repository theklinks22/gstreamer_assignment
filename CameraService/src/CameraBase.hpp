#pragma once

#include <nlohmann/json.hpp>
#include <string>

using json = nlohmann::json;

namespace camera_service {
/**
 * @brief Abstract base class for camera implementations.
 */
class CameraBase {
   public:
    virtual ~CameraBase() = default;

    /**
     * @brief Start the camera stream.
     * @return The stream URL.
     */
    virtual std::string startStream() = 0;

    /**
     * @brief Stop the camera stream.
     * @return True if successful.
     */
    virtual bool stopStream() = 0;

    /**
     * @brief Get the camera status.
     * @return Status string.
     */
    virtual std::string getStatus() = 0;
};
}  // namespace camera_service
