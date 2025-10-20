#pragma once

#include <gst/gst.h>

#include <chrono>
#include <functional>
#include <mutex>
#include <string>
#include <thread>

#include "GstreamerInterface.hpp"

using namespace endpoint_service;

/**
 * @brief GStreamer implementation for video streaming.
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
     * @brief Set a callback to be called when streaming stops.
     * @param callback The callback function.
     */
    void setStopCallback(std::function<void()> callback) override;

    /**
     * @brief Start playing video from the given URI.
     * @param videoUri The URI of the video stream.
     * @return True if successful.
     */
    bool playVideo(const std::string& videoUri) override;

    /**
     * @brief Stop the video stream.
     * @return True if successful.
     */
    bool stopVideo() override;

    /**
     * @brief Check if streaming is active.
     * @return True if streaming.
     */
    bool isStreaming() const override;

   private:
    /**
     * @brief GStreamer bus callback for handling messages.
     * @param bus The GStreamer bus.
     * @param message The GStreamer message.
     * @param data User data pointer.
     * @return TRUE to continue receiving messages, FALSE to stop.
     */
    static gboolean bus_callback(GstBus* bus, GstMessage* message, gpointer data);

    /**
     * @brief Handle a GStreamer message.
     * @param bus The GStreamer bus.
     * @param message The GStreamer message.
     * @return TRUE if handled, FALSE otherwise.
     */
    gboolean handle_message(GstBus* bus, GstMessage* message);

    /**
     * @brief Run the GStreamer main loop for the given URI.
     * @param uri The video stream URI.
     */
    void runMainLoop(const std::string& uri);

    /**
     * @brief Trigger the stop callback if set.
     */
    void triggerStopCallback();

    GstElement* gst_pipeline_;  ///< GStreamer pipeline element
    GMainLoop* loop_;           ///< GStreamer main loop

    std::function<void()> stopCallback_;  ///< Callback for stop event
    std::thread thread_;                  ///< Thread for running the main loop
    mutable std::mutex mutex_;            ///< Mutex for thread safety
    bool streamingStarted_;               ///< Indicates if streaming has started
};
