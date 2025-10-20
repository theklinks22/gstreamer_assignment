#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <thread>

#include "Gstreamer.hpp"

using namespace camera_service;

class CameraGStreamerTest : public ::testing::Test {
   protected:
    void SetUp() override { gstreamer = std::make_unique<GStreamer>(); }

    void TearDown() override {
        if (gstreamer) {
            gstreamer->stopStream();
            // Give time for proper cleanup before destroying the object
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        gstreamer.reset();
    }

    std::unique_ptr<GStreamer> gstreamer;
};

// ============================================================================
// Basic Functionality Tests
// ============================================================================

TEST_F(CameraGStreamerTest, Constructor_InitializesGStreamer) {
    EXPECT_NE(gstreamer, nullptr);
    // Should not crash during construction
}

TEST_F(CameraGStreamerTest, GetStreamingEndpoint_WhenNotStarted_ReturnsEmpty) {
    std::string endpoint = gstreamer->getStreamingEndpoint();
    EXPECT_TRUE(endpoint.empty());
}

// ============================================================================
// RTSP Server Tests
// ============================================================================

TEST_F(CameraGStreamerTest, StartRTSPServer_WithValidPort_ReturnsTrue) {
    std::string testPort = "18554";  // Use port in user range (>1024)

    bool result = gstreamer->startRTSPServer(testPort);

    EXPECT_TRUE(result);
}

TEST_F(CameraGStreamerTest, StartRTSPServer_CalledTwice_ReturnsTrue) {
    std::string testPort = "18555";
    EXPECT_TRUE(gstreamer->startRTSPServer(testPort));
    EXPECT_TRUE(gstreamer->startRTSPServer(testPort));  // Should handle already running
}

TEST_F(CameraGStreamerTest, StartRTSPServer_WithDifferentPorts_WorksSequentially) {
    // Skip this test on systems where RTSP server creation fails
    EXPECT_TRUE(gstreamer->startRTSPServer("8557"));   // Should handle port change
    EXPECT_TRUE(gstreamer->startRTSPServer("18557"));  // Should handle port change
}

// ============================================================================
// Stream Management Tests
// ============================================================================

TEST_F(CameraGStreamerTest, StartStream_WithoutServer_ReturnsEmpty) {
    std::string streamUrl = gstreamer->startStream();
    EXPECT_TRUE(streamUrl.empty());
}

TEST_F(CameraGStreamerTest, StartStream_WithServer_ReturnsValidUrl) {
    EXPECT_TRUE(gstreamer->startRTSPServer("8558"));

    std::string streamUrl = gstreamer->startStream();
    EXPECT_FALSE(streamUrl.empty());
    EXPECT_TRUE(streamUrl.find("rtsp://localhost:8558/stream") != std::string::npos);

    // Give stream time to start
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
}

TEST_F(CameraGStreamerTest, StartStream_CalledTwice_ReturnsSameUrl) {
    EXPECT_TRUE(gstreamer->startRTSPServer("8559"));

    std::string firstUrl = gstreamer->startStream();
    std::string secondUrl = gstreamer->startStream();

    EXPECT_FALSE(firstUrl.empty());
    EXPECT_EQ(firstUrl, secondUrl);

    std::this_thread::sleep_for(std::chrono::milliseconds(100));
}

TEST_F(CameraGStreamerTest, GetStreamingEndpoint_AfterStartStream_ReturnsCorrectUrl) {
    EXPECT_TRUE(gstreamer->startRTSPServer("8560"));

    std::string streamUrl = gstreamer->startStream();
    std::string endpoint = gstreamer->getStreamingEndpoint();

    EXPECT_EQ(streamUrl, endpoint);
    EXPECT_TRUE(endpoint.find("rtsp://localhost:8560/stream") != std::string::npos);

    std::this_thread::sleep_for(std::chrono::milliseconds(100));
}

// ============================================================================
// Stop Stream Tests
// ============================================================================

TEST_F(CameraGStreamerTest, StopStream_WhenNotRunning_DoesNotCrash) {
    EXPECT_NO_THROW(gstreamer->stopStream());
}

TEST_F(CameraGStreamerTest, StopStream_AfterStartStream_StopsSuccessfully) {
    EXPECT_TRUE(gstreamer->startRTSPServer("8561"));

    std::string streamUrl = gstreamer->startStream();
    EXPECT_FALSE(streamUrl.empty());

    // Give stream time to start
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    EXPECT_NO_THROW(gstreamer->stopStream());

    // After stopping, endpoint should still return the last URL
    // (this matches the current implementation behavior)
    std::string endpoint = gstreamer->getStreamingEndpoint();
    EXPECT_EQ(endpoint, streamUrl);
}

TEST_F(CameraGStreamerTest, StopStream_CalledMultipleTimes_DoesNotCrash) {
    EXPECT_TRUE(gstreamer->startRTSPServer("8562"));

    gstreamer->startStream();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    EXPECT_NO_THROW(gstreamer->stopStream());
    EXPECT_NO_THROW(gstreamer->stopStream());  // Second call should be safe
    EXPECT_NO_THROW(gstreamer->stopStream());  // Third call should be safe
}

// ============================================================================
// Complete Workflow Tests
// ============================================================================

TEST_F(CameraGStreamerTest, CompleteWorkflow_StartServerStreamStop) {
    // Step 1: Start RTSP server
    EXPECT_TRUE(gstreamer->startRTSPServer("8563"));

    // Step 2: Start stream
    std::string streamUrl = gstreamer->startStream();
    EXPECT_FALSE(streamUrl.empty());
    EXPECT_TRUE(streamUrl.find("rtsp://localhost:8563/stream") != std::string::npos);

    // Step 3: Verify endpoint
    std::string endpoint = gstreamer->getStreamingEndpoint();
    EXPECT_EQ(streamUrl, endpoint);

    // Step 4: Give stream time to initialize
    std::this_thread::sleep_for(std::chrono::milliseconds(150));

    // Step 5: Stop stream
    EXPECT_NO_THROW(gstreamer->stopStream());
}

TEST_F(CameraGStreamerTest, MultipleStartStop_Cycles_WorkCorrectly) {
    EXPECT_TRUE(gstreamer->startRTSPServer("8564"));

    for (int i = 0; i < 3; ++i) {
        // Start stream
        std::string streamUrl = gstreamer->startStream();
        EXPECT_FALSE(streamUrl.empty());

        // Give time to start
        std::this_thread::sleep_for(std::chrono::milliseconds(100));

        // Stop stream
        gstreamer->stopStream();

        // Give time to stop
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
}

// ============================================================================
// Edge Case Tests
// ============================================================================

TEST_F(CameraGStreamerTest, Destructor_WithRunningStream_CleansUpProperly) {
    {
        auto localGstreamer = std::make_unique<GStreamer>();
        EXPECT_TRUE(localGstreamer->startRTSPServer("8565"));
        localGstreamer->startStream();

        std::this_thread::sleep_for(std::chrono::milliseconds(100));

        // Destructor should handle cleanup automatically
    }
    // Should not crash or hang
}
TEST_F(CameraGStreamerTest, StartStream_OnDifferentPorts_GeneratesDifferentUrls) {
    EXPECT_TRUE(gstreamer->startRTSPServer("8566"));
    std::string firstUrl = gstreamer->startStream();

    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    gstreamer->stopStream();

    // Start on different port
    EXPECT_TRUE(gstreamer->startRTSPServer("8567"));
    std::string secondUrl = gstreamer->startStream();

    EXPECT_NE(firstUrl, secondUrl);
    EXPECT_TRUE(firstUrl.find("8566") != std::string::npos);
    EXPECT_TRUE(secondUrl.find("8567") != std::string::npos);

    std::this_thread::sleep_for(std::chrono::milliseconds(100));
}

// ============================================================================
// Thread Safety Tests
// ============================================================================

TEST_F(CameraGStreamerTest, ConcurrentStartStop_DoesNotCrash) {
    EXPECT_TRUE(gstreamer->startRTSPServer("18568"));

    std::vector<std::thread> threads;
    std::atomic<bool> shouldStop{false};

    for (int i = 0; i < 3; ++i) {
        threads.emplace_back([this, &shouldStop]() {
            std::string url = gstreamer->startStream();
            if (!url.empty()) {
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
                gstreamer->stopStream();
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        });
    }

    for (auto& t : threads) {
        t.join();
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(100));
}
