#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <chrono>
#include <thread>

#include "Gstreamer.hpp"

using namespace endpoint_service;

class GStreamerUnitTest : public ::testing::Test {
   protected:
    void SetUp() override { gstreamer = std::make_unique<GStreamer>(); }

    void TearDown() override {
        if (gstreamer) {
            gstreamer->stopVideo();
        }
        gstreamer.reset();
    }

    std::unique_ptr<GStreamer> gstreamer;
};

TEST_F(GStreamerUnitTest, Constructor_DoesNotCrash) { EXPECT_NE(gstreamer, nullptr); }

TEST_F(GStreamerUnitTest, SetStopCallback_DoesNotCrash) {
    bool callbackCalled = false;

    EXPECT_NO_THROW(gstreamer->setStopCallback([&callbackCalled]() { callbackCalled = true; }));
}

// Test that doesn't involve threading race conditions
TEST_F(GStreamerUnitTest, PlayVideo_BasicCall_ReturnsTrue) {
    // Just test that the method returns true without immediate stopping
    EXPECT_TRUE(gstreamer->playVideo("rtsp://test-basic"));
    // Let destructor handle cleanup to avoid race conditions
}

// Test basic functionality with minimal race condition risk
TEST_F(GStreamerUnitTest, PlayVideo_ReturnsTrue) {
    EXPECT_TRUE(gstreamer->playVideo("rtsp://test-stream"));

    // Give the thread sufficient time to initialize
    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    gstreamer->stopVideo();
}

TEST_F(GStreamerUnitTest, PlayVideo_WhenAlreadyPlaying_ReturnsTrue) {
    EXPECT_TRUE(gstreamer->playVideo("rtsp://test1"));

    // Give the first thread time to start and initialize
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    EXPECT_TRUE(gstreamer->playVideo("rtsp://test2"));  // Should return true but not start new

    // Give time before stopping
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    gstreamer->stopVideo();
}

TEST_F(GStreamerUnitTest, StopVideo_WhenNotPlaying_ReturnsFalse) {
    EXPECT_FALSE(gstreamer->stopVideo());
}

TEST_F(GStreamerUnitTest, StopVideo_AfterPlay_ReturnsTrue) {
    gstreamer->playVideo("rtsp://test");
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_TRUE(gstreamer->stopVideo());
}

TEST_F(GStreamerUnitTest, MultipleStopCalls_SafeToCall) {
    gstreamer->playVideo("rtsp://test");
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    EXPECT_TRUE(gstreamer->stopVideo());
    EXPECT_FALSE(gstreamer->stopVideo());  // Second call should return false
}

// Test that the callback can be set and changed
TEST_F(GStreamerUnitTest, SetStopCallback_CanBeChangedMultipleTimes) {
    int callbackCount = 0;

    gstreamer->setStopCallback([&callbackCount]() { callbackCount = 1; });
    gstreamer->setStopCallback([&callbackCount]() { callbackCount = 2; });
    gstreamer->setStopCallback([&callbackCount]() { callbackCount = 3; });

    // Should not crash when changing callbacks
    EXPECT_EQ(callbackCount, 0);  // Callbacks haven't been triggered yet
}

// Test isStreaming method
TEST_F(GStreamerUnitTest, IsStreaming_WhenNotPlaying_ReturnsFalse) {
    EXPECT_FALSE(gstreamer->isStreaming());
}

TEST_F(GStreamerUnitTest, IsStreaming_ImmediatelyAfterPlay_ReturnsFalse) {
    gstreamer->playVideo("rtsp://test");

    // Should return false immediately since streaming hasn't started yet
    EXPECT_FALSE(gstreamer->isStreaming());

    gstreamer->stopVideo();
}

TEST_F(GStreamerUnitTest, IsStreaming_AfterStop_ReturnsFalse) {
    gstreamer->playVideo("rtsp://test");
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    gstreamer->stopVideo();

    // Should return false after stopping
    EXPECT_FALSE(gstreamer->isStreaming());
}

TEST_F(GStreamerUnitTest, IsStreaming_WithActivePipeline_ChecksGStreamerState) {
    gstreamer->playVideo("rtsp://test");

    // Give some time for the pipeline to be created and thread to start
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    // This should now execute the gst_element_get_state path
    // Since the RTSP connection will fail, streamingStarted_ will be false
    // and isStreaming() should return false even with an active pipeline
    EXPECT_FALSE(gstreamer->isStreaming());

    gstreamer->stopVideo();
}

TEST_F(GStreamerUnitTest, IsStreaming_MultipleCallsWithActivePipeline_AllReturnFalse) {
    gstreamer->playVideo("rtsp://test");

    // Give time for pipeline setup
    std::this_thread::sleep_for(std::chrono::milliseconds(150));

    // Multiple calls should all execute the pipeline state checking code
    EXPECT_FALSE(gstreamer->isStreaming());
    EXPECT_FALSE(gstreamer->isStreaming());
    EXPECT_FALSE(gstreamer->isStreaming());

    gstreamer->stopVideo();
}
