#pragma once

#include <memory>
#include <nlohmann/json.hpp>

#include "CameraInterface.hpp"
#include "crow.h"

using json = nlohmann::json;

namespace camera_service {

/**
 * @brief REST server for camera control.
 */
class RestServer {
   public:
    /**
     * @brief Construct a new RestServer object.
     * @param port The port to listen on.
     */
    RestServer(int port = 8080);

    /**
     * @brief Start the REST server.
     */
    void start();

    /**
     * @brief Stop the REST server.
     */
    void stop();

   private:
    void setupRoutes();
    crow::response createErrorResponse(const std::string& message, int code = 400);
    crow::response createJsonResponse(const json& data, int code = 200);

    crow::SimpleApp app_;
    std::unique_ptr<CameraInterface> camera_interface_;
    int port_;
};

}  // namespace camera_service
