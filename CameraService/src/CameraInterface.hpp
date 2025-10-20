#pragma once

#include <spdlog/spdlog.h>

#include <functional>
#include <memory>
#include <nlohmann/json.hpp>
#include <string>

#include "VirtualCamera.hpp"

using json = nlohmann::json;

namespace camera_service {
/**
 * @brief Interface for camera control logic.
 */
class CameraInterface {
   public:
    CameraInterface();

    // Constructor with factory function for testing
    explicit CameraInterface(std::function<std::unique_ptr<VirtualCamera>()> cameraFactory);

    ~CameraInterface() = default;

    /**
     * @brief Initialize the camera.
     * @return JSON response.
     */
    json initCamera();

    /**
     * @brief Handle a camera command.
     * @param command The JSON command.
     * @return JSON response.
     */
    json handleCommand(const json& command);

    /**
     * @brief Get the camera status.
     * @return JSON response.
     */
    json getStatusCheck();

   private:
    std::unique_ptr<VirtualCamera> virtual_camera_;
    std::function<std::unique_ptr<VirtualCamera>()> camera_factory_;

    bool hasActiveCamera() const;
};
}  // namespace camera_service