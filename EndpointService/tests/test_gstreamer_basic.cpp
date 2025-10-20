#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <thread>

#include "Gstreamer.hpp"

using namespace endpoint_service;

class GStreamerBasicTest : public ::testing::Test {
   protected:
    void SetUp() override {
        // Initialize GStreamer for testing
        gstreamer = std::make_unique<GStreamer>();
    }

    void TearDown() override {
        // Ensure clean shutdown
        if (gstreamer) {
            gstreamer->stopVideo();
        }
        gstreamer.reset();
    }

    std::unique_ptr<GStreamer> gstreamer;
};

TEST_F(GStreamerBasicTest, Constructor_DoesNotCrash) {
    // Just creating the object should work
    EXPECT_NE(gstreamer, nullptr);
}

TEST_F(GStreamerBasicTest, SetStopCallback_DoesNotCrash) {
    bool callbackCalled = false;

    // Should not crash when setting callback
    EXPECT_NO_THROW(gstreamer->setStopCallback([&callbackCalled]() { callbackCalled = true; }));
}

TEST_F(GStreamerBasicTest, PlayVideo_WithInvalidUri_ReturnsTrue) {
    // Even with invalid URI, playVideo should return true (it starts the attempt)
    EXPECT_TRUE(gstreamer->playVideo("invalid://uri"));

    // Give it a moment to fail, then stop
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    gstreamer->stopVideo();
}

TEST_F(GStreamerBasicTest, PlayVideo_WhenAlreadyPlaying_ReturnsTrue) {
    // Start first video
    EXPECT_TRUE(gstreamer->playVideo("rtsp://test1"));

    // Try to start second video while first is playing
    EXPECT_TRUE(gstreamer->playVideo("rtsp://test2"));

    gstreamer->stopVideo();
}

TEST_F(GStreamerBasicTest, StopVideo_WhenNotPlaying_ReturnsFalse) {
    // Should return false when no video is playing
    EXPECT_FALSE(gstreamer->stopVideo());
}

TEST_F(GStreamerBasicTest, StopVideo_AfterPlay_ReturnsTrue) {
    gstreamer->playVideo("rtsp://test");

    // Give thread a moment to start
    std::this_thread::sleep_for(std::chrono::milliseconds(10));

    EXPECT_TRUE(gstreamer->stopVideo());
}

TEST_F(GStreamerBasicTest, MultipleStopCalls_DoNotCrash) {
    gstreamer->playVideo("rtsp://test");
    std::this_thread::sleep_for(std::chrono::milliseconds(10));

    // Multiple stop calls should be safe
    EXPECT_TRUE(gstreamer->stopVideo());
    EXPECT_FALSE(gstreamer->stopVideo());
    EXPECT_FALSE(gstreamer->stopVideo());
}

TEST_F(GStreamerBasicTest, CallbackThreadSafety_DoesNotCrash) {
    std::atomic<int> callbackCount{0};

    gstreamer->setStopCallback([&callbackCount]() { callbackCount++; });

    // Start and stop quickly multiple times
    for (int i = 0; i < 3; ++i) {
        gstreamer->playVideo("rtsp://test" + std::to_string(i));
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        gstreamer->stopVideo();
    }

    // Should not crash due to race conditions
}

// Test destructor behavior
TEST_F(GStreamerBasicTest, Destructor_StopsPlayingVideo) {
    {
        GStreamer localGstreamer;
        localGstreamer.playVideo("rtsp://test");
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        // Destructor should be called here and stop video
    }
    // Should not hang or crash
}
