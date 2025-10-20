#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <chrono>
#include <nlohmann/json.hpp>
#include <thread>

#include "Logger.h"
#include "MockGStreamer.hpp"
#include "VirtualCamera.hpp"

using json = nlohmann::json;
using namespace camera_service;
using ::testing::Return;

const std::string DEFAULT_PORT = "8554";
const std::string DEFAULT_STREAM_URL = "rtsp://localhost:8554/stream";

// ============================================================================
// VirtualCamera Tests (Basic Camera Functions)
// ============================================================================

class VirtualCameraTest : public ::testing::Test {
   protected:
    void SetUp() override {
        auto mockGStreamer = std::make_unique<MockGStreamer>();
        mockGStreamerPtr = mockGStreamer.get();

        EXPECT_CALL(*mockGStreamerPtr, startRTSPServer(DEFAULT_PORT)).WillOnce(Return(true));

        camera = std::make_unique<VirtualCamera>(std::move(mockGStreamer));
    }

    void TearDown() override { camera.reset(); }

    std::unique_ptr<VirtualCamera> camera;
    MockGStreamer* mockGStreamerPtr;
};

// ============================================================================
// Constructor Tests
// ============================================================================

TEST_F(VirtualCameraTest, Constructor_WithValidGStreamer_ShouldSucceed) {
    EXPECT_NE(camera, nullptr);
}

TEST(VirtualCameraConstructorTest, Constructor_WithNullGStreamer_ShouldThrow) {
    EXPECT_THROW(VirtualCamera camera(nullptr), std::invalid_argument);
}

TEST(VirtualCameraConstructorTest, Constructor_DefaultConstructor_ShouldSucceed) {
    EXPECT_NO_THROW(VirtualCamera camera);
}

TEST(VirtualCameraConstructorTest, Constructor_WithValidGStreamer_ShouldSucceed) {
    auto mockGStreamer = std::make_unique<MockGStreamer>();

    EXPECT_NO_THROW(VirtualCamera camera(std::move(mockGStreamer)));
}

// ============================================================================
// Status Tests
// ============================================================================

TEST_F(VirtualCameraTest, GetStatus_InitialState_ShouldReturnReady) {
    std::string status = camera->getStatus();
    EXPECT_FALSE(status.empty());
    EXPECT_EQ(status, "ready");
}

TEST_F(VirtualCameraTest, GetStatus_WhileStreaming_ShouldReturnStreaming) {
    EXPECT_CALL(*mockGStreamerPtr, startStream()).WillOnce(Return(DEFAULT_STREAM_URL));
    EXPECT_EQ(camera->startStream(), DEFAULT_STREAM_URL);

    std::string status = camera->getStatus();
    EXPECT_EQ(status, "streaming");
}

TEST_F(VirtualCameraTest, GetStatus_AfterStoppingStream_ShouldReturnReady) {
    // Start streaming - only expect startStream call since startRTSPServer was already called in
    // constructor
    EXPECT_CALL(*mockGStreamerPtr, startStream()).WillOnce(Return(DEFAULT_STREAM_URL));
    EXPECT_EQ(camera->startStream(), DEFAULT_STREAM_URL);

    // Stop streaming
    EXPECT_CALL(*mockGStreamerPtr, stopStream());
    EXPECT_TRUE(camera->stopStream());

    std::string status = camera->getStatus();
    EXPECT_EQ(status, "ready");
}

TEST_F(VirtualCameraTest, GetStatus_ShouldBeConsistent) {
    std::string status1 = camera->getStatus();
    std::string status2 = camera->getStatus();
    EXPECT_EQ(status1, status2);
}

// ============================================================================
// Streaming Tests
// ============================================================================

TEST_F(VirtualCameraTest, StartStream_ShouldReturnDefaultStreamURL) {
    EXPECT_CALL(*mockGStreamerPtr, startStream()).WillOnce(Return(DEFAULT_STREAM_URL));

    EXPECT_EQ(camera->startStream(), DEFAULT_STREAM_URL);
}

TEST_F(VirtualCameraTest, StartStream_RTSPServerFails_ShouldReturnEmptyString) {
    // Create a separate camera instance where RTSP server startup fails
    auto failingMockGStreamer = std::make_unique<MockGStreamer>();
    auto* failingMockPtr = failingMockGStreamer.get();

    // Expect RTSP server to fail during construction
    EXPECT_CALL(*failingMockPtr, startRTSPServer(DEFAULT_PORT)).WillOnce(Return(false));

    VirtualCamera failingCamera(std::move(failingMockGStreamer));

    EXPECT_EQ(failingCamera.startStream(), "");
}

TEST_F(VirtualCameraTest, StartStream_LaunchStreamFails_ShouldReturnEmptyString) {
    EXPECT_CALL(*mockGStreamerPtr, startStream()).WillOnce(Return(""));

    EXPECT_EQ(camera->startStream(), "");
}

TEST_F(VirtualCameraTest, StopStream_ShouldReturnTrue) {
    // First start the stream
    EXPECT_CALL(*mockGStreamerPtr, startStream()).WillOnce(Return(DEFAULT_STREAM_URL));
    EXPECT_EQ(camera->startStream(), DEFAULT_STREAM_URL);

    // Then stop it
    EXPECT_CALL(*mockGStreamerPtr, stopStream());
    EXPECT_TRUE(camera->stopStream());
}

TEST_F(VirtualCameraTest, StopStream_WhenNotStreaming_ShouldReturnTrue) {
    EXPECT_TRUE(camera->stopStream());
}

TEST_F(VirtualCameraTest, StartStream_CanBeCalledMultipleTimes) {
    // First call should work
    EXPECT_CALL(*mockGStreamerPtr, startStream()).WillOnce(Return(DEFAULT_STREAM_URL));
    EXPECT_EQ(camera->startStream(), DEFAULT_STREAM_URL);

    EXPECT_CALL(*mockGStreamerPtr, getStreamingEndpoint()).WillOnce(Return(DEFAULT_STREAM_URL));
    EXPECT_EQ(camera->startStream(), DEFAULT_STREAM_URL);
}

TEST_F(VirtualCameraTest, StopStream_CanBeCalledMultipleTimes) {
    // First start the stream
    EXPECT_CALL(*mockGStreamerPtr, startStream()).WillOnce(Return(DEFAULT_STREAM_URL));
    EXPECT_EQ(camera->startStream(), DEFAULT_STREAM_URL);

    // First stop should call GStreamer
    EXPECT_CALL(*mockGStreamerPtr, stopStream());
    EXPECT_TRUE(camera->stopStream());

    // Second stop should return true without calling GStreamer (already
    // stopped)
    EXPECT_TRUE(camera->stopStream());
}

TEST_F(VirtualCameraTest, StreamingLifecycle_StartThenStop) {
    EXPECT_CALL(*mockGStreamerPtr, startStream()).WillOnce(Return(DEFAULT_STREAM_URL));
    EXPECT_CALL(*mockGStreamerPtr, stopStream());

    EXPECT_EQ(camera->startStream(), DEFAULT_STREAM_URL);
    EXPECT_TRUE(camera->stopStream());
}

TEST_F(VirtualCameraTest, StreamingLifecycle_MultipleStartStopCycles) {
    for (int i = 0; i < 3; ++i) {
        EXPECT_CALL(*mockGStreamerPtr, startStream()).WillOnce(Return(DEFAULT_STREAM_URL));
        EXPECT_CALL(*mockGStreamerPtr, stopStream());

        EXPECT_EQ(camera->startStream(), DEFAULT_STREAM_URL);
        EXPECT_TRUE(camera->stopStream());
    }
}

// ============================================================================
// Interface Compliance Tests
// ============================================================================

TEST_F(VirtualCameraTest, ImplementsCameraBase) {
    // Test that VirtualCamera can be used as CameraBase
    auto mockGStreamer = std::make_unique<MockGStreamer>();
    auto* mockPtr = mockGStreamer.get();

    // Setup expectations for constructor calls
    EXPECT_CALL(*mockPtr, startRTSPServer(DEFAULT_PORT)).WillOnce(Return(true));

    std::unique_ptr<CameraBase> basePtr = std::make_unique<VirtualCamera>(std::move(mockGStreamer));

    // Setup expectations for startStream
    EXPECT_CALL(*mockPtr, startStream()).WillOnce(Return(DEFAULT_STREAM_URL));
    EXPECT_EQ(basePtr->startStream(), DEFAULT_STREAM_URL);

    // Setup expectations for stopStream
    EXPECT_CALL(*mockPtr, stopStream());
    EXPECT_TRUE(basePtr->stopStream());

    EXPECT_FALSE(basePtr->getStatus().empty());
}