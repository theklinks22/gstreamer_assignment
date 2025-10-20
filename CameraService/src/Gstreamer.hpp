#include <gst/gst.h>
#include <gst/rtsp-server/rtsp-server.h>
#include <spdlog/spdlog.h>

#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

#include "GStreamerInterface.hpp"

namespace camera_service {

/**
 * @brief GStreamer implementation for RTSP video streaming in CameraService.
 */
class GStreamer : public GStreamerInterface {
   public:
    /**
     * @brief Construct a new GStreamer object.
     */
    GStreamer();

    /**
     * @brief Destroy the GStreamer object.
     */
    ~GStreamer();

    /**
     * @brief Start the RTSP server on the specified port.
     * @param port The port to listen on.
     * @return True if the server started successfully.
     */
    bool startRTSPServer(const std::string& port) override;

    /**
     * @brief Start the RTSP video stream.
     * @return The streaming endpoint URL if successful, empty string otherwise.
     */
    std::string startStream() override;

    /**
     * @brief Get the current streaming endpoint URL.
     * @return The streaming endpoint URL.
     */
    std::string getStreamingEndpoint() const override;

    /**
     * @brief Stop the RTSP video stream and clean up resources.
     */
    void stopStream() override;

   private:
    GstRTSPServer* server_ = nullptr;                  ///< RTSP server instance
    GstRTSPMountPoints* mounts_ = nullptr;             ///< RTSP mount points
    GstRTSPMediaFactory* factory_ = nullptr;           ///< RTSP media factory
    GstRTSPSessionPool* pool_ = nullptr;               ///< RTSP session pool
    GMainLoop* loop_ = nullptr;                        ///< Main event loop
    GMainContext* main_context_ = nullptr;             ///< Main context for event loop
    GstState current_state_ = GST_STATE_NULL;          ///< Current GStreamer state
    GstState pending_state_ = GST_STATE_VOID_PENDING;  ///< Pending GStreamer state
    std::string streaming_url_ = "";                   ///< Current streaming URL
    std::string port_ = "8554";                        ///< RTSP port (default 8554)
    std::thread loopThread_;                           ///< Thread for running the main loop
    std::atomic<bool> running_ = false;                ///< Indicates if streaming is active
    mutable std::mutex mutex_;                         ///< Mutex for thread safety
};

}  // namespace camera_service
