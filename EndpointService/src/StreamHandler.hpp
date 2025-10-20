#pragma once

#include <memory>
#include <nlohmann/json.hpp>
#include <string>

#include "Gstreamer.hpp"
#include "GstreamerInterface.hpp"
#include "HttpClient.hpp"
#include "HttpClientInterface.hpp"
using json = nlohmann::json;

using namespace endpoint_service;

/**
 * @brief Handles streaming operations and remote camera control for the EndpointService.
 */
class StreamHandler {
   public:
    /**
     * @brief Construct a StreamHandler with a camera API URL.
     * @param cameraApiUrl The base URL for the camera API.
     */
    StreamHandler(const std::string& cameraApiUrl);

    /**
     * @brief Construct a StreamHandler with injected GStreamer and HttpClient interfaces (for
     * testing/mocking).
     * @param cameraApiUrl The base URL for the camera API.
     * @param gstreamer Unique pointer to a GStreamerInterface implementation.
     * @param httpClient Unique pointer to a HttpClientInterface implementation.
     */
    StreamHandler(const std::string& cameraApiUrl, std::unique_ptr<GStreamerInterface> gstreamer,
                  std::unique_ptr<common::HttpClientInterface> httpClient);

    /**
     * @brief Destructor for StreamHandler.
     */
    ~StreamHandler();

    /**
     * @brief Handle a command in JSON format and dispatch to the appropriate method.
     * @param command The JSON command object.
     * @return JSON response indicating success or error.
     */
    json handleCommand(const json& command);

    // Local Stream control methods

    /**
     * @brief Initialize the remote camera via the API.
     * @return JSON response indicating success or error.
     */
    json initializeRemoteCamera();

    /**
     * @brief Start streaming video from the remote camera.
     * @return JSON response indicating success or error.
     */
    json streamVideo();

    /**
     * @brief Stop the video stream from the remote camera.
     * @return JSON response indicating success or error.
     */
    json stopVideo();

    // Remote Camera control methods

    /**
     * @brief Enable the camera stream via the API.
     * @return The stream URL if successful, or an empty string on failure.
     */
    std::string enableCameraStream();

    /**
     * @brief Disable the camera stream via the API.
     * @return JSON response indicating success or error.
     */
    json disableCameraStream();

    /**
     * @brief Get the current status of the camera via the API.
     * @return JSON object with camera status and streaming state.
     */
    json getCameraStatus();

   private:
    /**
     * @brief Check if the response from the API is OK.
     * @param response The JSON response object.
     * @return True if status is OK, false otherwise.
     */
    bool responseOk(const json response);

    /**
     * @brief Check if the camera is active based on the status payload.
     * @param payload The JSON status payload.
     * @return True if camera is active, false otherwise.
     */
    bool cameraIsActive(json payload);

    /**
     * @brief Check if the camera is currently streaming based on the status payload.
     * @param payload The JSON status payload.
     * @return True if camera is streaming, false otherwise.
     */
    bool cameraIsStreaming(json payload);

    /**
     * @brief Generate a JSON error response.
     * @param message The error message.
     * @return JSON object with error field.
     */
    json getErrorResponse(const std::string& message);

    /**
     * @brief Generate a JSON success response.
     * @param message The success message.
     * @return JSON object with success field.
     */
    json getSuccessResponse(const std::string& message);

    std::string cameraApiUrl_;                       ///< Base URL for the camera API
    std::unique_ptr<GStreamerInterface> gstreamer_;  ///< GStreamer interface for video streaming
    std::unique_ptr<common::HttpClientInterface> httpClient_;  ///< HTTP client for API requests
};
