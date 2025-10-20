#include "Gstreamer.hpp"

#include "Logger.h"

namespace camera_service {

const int MAX_SESSIONS = 10;

GStreamer::GStreamer() {
    // Initialize GStreamer
    if (!gst_is_initialized()) {
        gst_init(nullptr, nullptr);
        LOG_INFO("GStreamer initialized");
    }

    LOG_INFO("GStreamer instance created");
}

GStreamer::~GStreamer() {
    LOG_DEBUG("GStreamer destructor called");

    if (running_) {
        LOG_DEBUG("Stopping stream during destruction");
        stopStream();

        // Give time for threads to properly shut down
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    if (pool_) {
        LOG_DEBUG("Unreferencing session pool");
        g_object_unref(pool_);
        pool_ = nullptr;
    }

    if (server_) {
        LOG_DEBUG("Unreferencing RTSP server");
        g_object_unref(server_);
        server_ = nullptr;
    }

    if (main_context_) {
        LOG_DEBUG("Unreferencing main context");
        g_main_context_unref(main_context_);
        main_context_ = nullptr;
    }

    LOG_INFO("GStreamer instance destroyed");
}

bool GStreamer::startRTSPServer(const std::string& port) {
    std::lock_guard<std::mutex> lock(mutex_);

    port_ = port;
    LOG_INFO("Starting RTSP server on port: {}", port_);

    if (server_) {
        LOG_WARN("RTSP server already running on port: {}", port_);
        return true;  // Already started
    }

    server_ = gst_rtsp_server_new();
    if (!server_) {
        LOG_ERROR("Failed to create RTSP server");
        return false;
    }
    gst_rtsp_server_set_service(server_, port_.c_str());

    LOG_DEBUG("Creating RTSP session pool");
    pool_ = gst_rtsp_session_pool_new();
    if (!pool_) {
        LOG_ERROR("Failed to create session pool");
        g_object_unref(server_);
        server_ = nullptr;
        return false;
    }

    gst_rtsp_session_pool_set_max_sessions(pool_, MAX_SESSIONS);
    gst_rtsp_server_set_session_pool(server_, pool_);

    if (!main_context_) {
        main_context_ = g_main_context_new();
        if (!main_context_) {
            LOG_ERROR("Failed to create main context");
            g_object_unref(pool_);
            g_object_unref(server_);
            pool_ = nullptr;
            server_ = nullptr;
            return false;
        }
    }

    if (!gst_rtsp_server_attach(server_, main_context_)) {
        LOG_ERROR("Failed to attach RTSP server to main context");
        g_main_context_unref(main_context_);
        g_object_unref(pool_);
        g_object_unref(server_);
        main_context_ = nullptr;
        pool_ = nullptr;
        server_ = nullptr;
        return false;
    }

    LOG_INFO("RTSP server configured successfully");
    return server_ != nullptr;
}

std::string GStreamer::startStream() {
    std::lock_guard<std::mutex> lock(mutex_);

    if (running_) {
        LOG_WARN("Stream already running");
        return streaming_url_;
    }

    if (!server_) {
        LOG_ERROR("RTSP server not initialized");
        return "";
    }

    LOG_INFO("Starting RTSP stream");

    loop_ = g_main_loop_new(main_context_, FALSE);
    if (!loop_) {
        LOG_ERROR("Failed to create main loop");
        return "";
    }

    factory_ = gst_rtsp_media_factory_new();
    if (!factory_) {
        LOG_ERROR("Failed to create media factory");
        g_main_loop_unref(loop_);
        loop_ = nullptr;
        return "";
    }
    gst_rtsp_media_factory_set_launch(factory_,
                                      "( videotestsrc is-live=true pattern=ball ! "
                                      "video/x-raw,width=640,height=480,framerate=30/1 ! "
                                      "x264enc tune=zerolatency bitrate=2000 ! "
                                      "rtph264pay name=pay0 pt=96 config-interval=1 )");

    // Set the factory to be shared so all clients get the same stream
    gst_rtsp_media_factory_set_shared(factory_, TRUE);

    // Enable session-based authentication to ensure sessions are created
    gst_rtsp_media_factory_set_profiles(factory_, GST_RTSP_PROFILE_AVP);
    gst_rtsp_media_factory_set_protocols(
        factory_, (GstRTSPLowerTrans)(GST_RTSP_LOWER_TRANS_UDP | GST_RTSP_LOWER_TRANS_TCP));
    gst_rtsp_media_factory_set_latency(factory_, 200);

    mounts_ = gst_rtsp_server_get_mount_points(server_);
    if (!mounts_) {
        LOG_ERROR("Failed to get mount points");
        g_object_unref(factory_);
        factory_ = nullptr;
        g_main_loop_unref(loop_);
        loop_ = nullptr;
        return "";
    }

    gst_rtsp_mount_points_add_factory(mounts_, "/stream", factory_);
    g_object_unref(mounts_);
    mounts_ = nullptr;

    // The server is already attached to the main context, so we don't need to attach again
    running_ = true;
    loopThread_ = std::thread([this]() {
        LOG_INFO("RTSP stream available at rtsp://localhost:{}/stream", port_);
        g_main_loop_run(loop_);
        LOG_INFO("RTSP stream main loop ended");
    });

    streaming_url_ = "rtsp://localhost:" + port_ + "/stream";
    LOG_INFO("RTSP stream started successfully at {}", streaming_url_);
    return streaming_url_;
}

void GStreamer::stopStream() {
    std::lock_guard<std::mutex> lock(mutex_);

    LOG_INFO("Stopping RTSP stream");

    if (!running_) {
        LOG_WARN("Stream is not running");
        return;
    }

    running_ = false;

    if (server_ && pool_) {
        GList* sessions = gst_rtsp_session_pool_filter(pool_, nullptr, nullptr);
        guint session_count = sessions ? g_list_length(sessions) : 0;
        LOG_INFO("Active sessions before cleanup: {}", session_count);

        if (sessions && session_count > 0) {
            LOG_DEBUG("Found {} active sessions to clean up", session_count);
            for (GList* l = sessions; l != nullptr; l = l->next) {
                GstRTSPSession* session = GST_RTSP_SESSION(l->data);
                if (session) {
                    const gchar* session_id = gst_rtsp_session_get_sessionid(session);
                    LOG_DEBUG("Closing session: {}", session_id ? session_id : "unknown");
                    // Force session cleanup
                    gst_rtsp_session_pool_remove(pool_, session);
                }
            }
            g_list_free_full(sessions, g_object_unref);
        } else {
            LOG_INFO("No active sessions found in session pool");
        }

        guint cleanup_count = gst_rtsp_session_pool_cleanup(pool_);
        LOG_DEBUG("RTSP session pool cleaned up, removed {} additional sessions", cleanup_count);
    } else {
        LOG_WARN("Server or session pool is null - cannot check for active sessions");
    }

    if (loop_) {
        LOG_DEBUG("Quitting main loop");
        g_main_loop_quit(loop_);
    }

    if (loopThread_.joinable()) {
        LOG_DEBUG("Waiting for stream thread to finish");
        loopThread_.join();
    }

    if (server_ && factory_) {
        LOG_DEBUG("Removing factory from server");
        mounts_ = gst_rtsp_server_get_mount_points(server_);
        if (mounts_) {
            LOG_DEBUG("Removing factory from mount points");
            gst_rtsp_mount_points_remove_factory(mounts_, "/stream");
            g_object_unref(mounts_);
            mounts_ = nullptr;
        }
    }

    if (factory_) {
        g_object_unref(factory_);
        factory_ = nullptr;
    }

    if (loop_) {
        g_main_loop_unref(loop_);
        loop_ = nullptr;
    }

    LOG_INFO("RTSP stream stopped successfully");
}

std::string GStreamer::getStreamingEndpoint() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return streaming_url_;
}

}  // namespace camera_service
