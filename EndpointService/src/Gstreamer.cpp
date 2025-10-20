#include "Gstreamer.hpp"

#include "Logger.h"

using namespace endpoint_service;

GStreamer::GStreamer() : gst_pipeline_(nullptr), loop_(nullptr), streamingStarted_(false) {
    gst_init(nullptr, nullptr);
}

GStreamer::~GStreamer() { stopVideo(); }

void GStreamer::setStopCallback(std::function<void()> callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    stopCallback_ = std::move(callback);
}

bool GStreamer::playVideo(const std::string& videoUri) {
    LOG_INFO("Play video request received for URI: {}", videoUri);
    std::lock_guard<std::mutex> lock(mutex_);
    if (thread_.joinable()) {
        LOG_WARN("Video is already playing");
        return true;
    }
    streamingStarted_ = false;

    thread_ = std::thread(&GStreamer::runMainLoop, this, videoUri);
    return true;
}

bool GStreamer::stopVideo() {
    LOG_INFO("Stop video request received");

    // Local scope to avoid holding mutex while waiting for thread
    bool shouldStop = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!thread_.joinable()) {
            LOG_WARN("No video is currently playing");
            return false;
        }
        shouldStop = true;
    }

    if (shouldStop && loop_) {
        g_main_loop_quit(loop_);
    }

    if (thread_.joinable()) {
        thread_.join();
    }

    if (gst_pipeline_) {
        gst_element_set_state(gst_pipeline_, GST_STATE_NULL);
        gst_object_unref(gst_pipeline_);
        gst_pipeline_ = nullptr;
    }

    return true;
}

void GStreamer::runMainLoop(const std::string& videoUri) {
    std::string pipeline = "rtspsrc location=" + videoUri +
                           " latency=100 retry=5 buffer-mode=1 drop-on-latency=true "
                           "! rtph264depay "
                           "! avdec_h264 "
                           "! autovideosink";

    GError* err = nullptr;
    gst_pipeline_ = gst_parse_launch(pipeline.c_str(), &err);
    if (!gst_pipeline_) {
        LOG_ERROR("Failed to create pipeline: {}", err->message);
        g_clear_error(&err);
        streamingStarted_ = false;
        return;
    }

    GstBus* bus = gst_element_get_bus(gst_pipeline_);
    gst_bus_add_watch(bus, &GStreamer::bus_callback, this);
    gst_object_unref(bus);

    loop_ = g_main_loop_new(nullptr, FALSE);

    GstStateChangeReturn ret = gst_element_set_state(gst_pipeline_, GST_STATE_PLAYING);
    if (ret == GST_STATE_CHANGE_FAILURE) {
        LOG_ERROR("Failed to set pipeline to PLAYING state");
        streamingStarted_ = false;
        if (loop_) {
            g_main_loop_unref(loop_);
            loop_ = nullptr;
        }
        return;
    }

    LOG_INFO("Pipeline set to PLAYING state");

    g_main_loop_run(loop_);

    if (loop_) {
        g_main_loop_unref(loop_);
        loop_ = nullptr;
    }
}

gboolean GStreamer::bus_callback(GstBus* bus, GstMessage* msg, gpointer data) {
    return static_cast<GStreamer*>(data)->handle_message(bus, msg);
}

gboolean GStreamer::handle_message(GstBus* /*bus*/, GstMessage* msg) {
    switch (GST_MESSAGE_TYPE(msg)) {
        case GST_MESSAGE_EOS:
            LOG_INFO("End-of-Stream (EOS) received");
            if (loop_) g_main_loop_quit(loop_);
            triggerStopCallback();
            break;

        case GST_MESSAGE_ERROR: {
            GError* err = nullptr;
            gchar* dbg = nullptr;
            gst_message_parse_error(msg, &err, &dbg);
            LOG_ERROR("{}", err->message);
            LOG_DEBUG("Error Debug: {}", (dbg ? dbg : "none"));
            g_clear_error(&err);
            g_free(dbg);
            streamingStarted_ = false;
            if (loop_) g_main_loop_quit(loop_);
            triggerStopCallback();
            break;
        }

        case GST_MESSAGE_STATE_CHANGED: {
            GstState old_state, new_state, pending_state;
            gst_message_parse_state_changed(msg, &old_state, &new_state, &pending_state);

            // Only track state changes from the pipeline itself, not individual elements
            if (GST_MESSAGE_SRC(msg) == GST_OBJECT(gst_pipeline_)) {
                if (new_state == GST_STATE_PLAYING) {
                    streamingStarted_ = true;
                    LOG_INFO("Streaming successfully started");
                }
            }

            LOG_INFO("State changed from {} to {}", gst_element_state_get_name(old_state),
                     gst_element_state_get_name(new_state));
            break;
        }

        default:
            LOG_INFO("[Bus] {}", GST_MESSAGE_TYPE_NAME(msg));
            break;
    }
    return TRUE;
}

void GStreamer::triggerStopCallback() {
    if (stopCallback_) {
        std::thread([this]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            stopCallback_();
        }).detach();
    }
}

bool GStreamer::isStreaming() const {
    std::lock_guard<std::mutex> lock(mutex_);

    if (!gst_pipeline_ || !thread_.joinable()) {
        return false;
    }

    GstState state;
    GstState pending;
    GstStateChangeReturn ret = gst_element_get_state(gst_pipeline_, &state, &pending, 0);

    return (ret != GST_STATE_CHANGE_FAILURE && state == GST_STATE_PLAYING && streamingStarted_);
}