#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <chrono>
#include <nlohmann/json.hpp>
#include <thread>

#include "CameraInterface.hpp"
#include "Logger.h"
#include "MockGStreamer.hpp"
#include "VirtualCamera.hpp"

using json = nlohmann::json;
using namespace camera_service;
using ::testing::Return;

// ============================================================================
// CameraInterface Tests
// ============================================================================

class CameraInterfaceTest : public ::testing::Test {
   protected:
    void SetUp() override {
        // Create a factory that returns VirtualCamera with MockGStreamer
        auto cameraFactory = []() -> std::unique_ptr<VirtualCamera> {
            auto mockGStreamer = std::make_unique<MockGStreamer>();
            return std::make_unique<VirtualCamera>(std::move(mockGStreamer));
        };

        cameraInterface = std::make_unique<CameraInterface>(cameraFactory);
    }

    void TearDown() override { cameraInterface.reset(); }

    std::unique_ptr<CameraInterface> cameraInterface;
};

TEST_F(CameraInterfaceTest, Constructor_ShouldSucceed) { EXPECT_NE(cameraInterface, nullptr); }

TEST_F(CameraInterfaceTest, InitCamera_ShouldCreateVirtualCameraInstance) {
    json response = cameraInterface->initCamera();
    EXPECT_TRUE(response.is_object());
    EXPECT_TRUE(response.contains("status"));
    EXPECT_EQ(response["status"], "OK");
}

TEST_F(CameraInterfaceTest, InitCamera_CalledTwice_ShouldReturnExistingInstance) {
    json response1 = cameraInterface->initCamera();
    json response2 = cameraInterface->initCamera();

    EXPECT_EQ(response1["status"], "OK");
    EXPECT_EQ(response2["status"], "OK");
}

TEST_F(CameraInterfaceTest, GetStatusCheck_WithoutInit_ShouldReturnInactive) {
    json response = cameraInterface->getStatusCheck();
    EXPECT_TRUE(response.is_object());
    EXPECT_TRUE(response.contains("status"));
    EXPECT_TRUE(response.contains("camera_status"));
    EXPECT_TRUE(response.contains("streaming"));

    EXPECT_EQ(response["status"], "OK");
    EXPECT_EQ(response["camera_status"], "inactive");
    EXPECT_EQ(response["streaming"], "false");
}

TEST_F(CameraInterfaceTest, GetStatusCheck_AfterInit_ShouldReturnActive) {
    cameraInterface->initCamera();
    json response = cameraInterface->getStatusCheck();

    EXPECT_EQ(response["status"], "OK");
    EXPECT_EQ(response["camera_status"], "active");
    EXPECT_EQ(response["streaming"], "false");
}

TEST_F(CameraInterfaceTest, HandleCommand_StartStream_ShouldWork) {
    cameraInterface->initCamera();

    json command = {{"command", "start_stream"}};
    json response = cameraInterface->handleCommand(command);

    EXPECT_TRUE(response.is_object());
    EXPECT_TRUE(response.contains("status"));

    // Clean up by stopping the stream to avoid hanging in destructor
    json stopCommand = {{"command", "stop_stream"}};
    cameraInterface->handleCommand(stopCommand);
}

TEST_F(CameraInterfaceTest, HandleCommand_StopStream_ShouldWork) {
    cameraInterface->initCamera();

    json startCommand = {{"command", "start_stream"}};
    cameraInterface->handleCommand(startCommand);

    json stopCommand = {{"command", "stop_stream"}};
    json response = cameraInterface->handleCommand(stopCommand);

    EXPECT_TRUE(response.is_object());
    EXPECT_TRUE(response.contains("status"));
}

TEST_F(CameraInterfaceTest, HandleCommand_WithoutInit_ShouldReturnError) {
    json command = {{"command", "start_stream"}};
    json response = cameraInterface->handleCommand(command);

    EXPECT_TRUE(response.is_object());
    EXPECT_TRUE(response.contains("status"));
    EXPECT_EQ(response["status"], "ERROR");
}

TEST_F(CameraInterfaceTest, HandleCommand_Invalidcommand_ShouldReturnError) {
    cameraInterface->initCamera();

    json command = {{"command", "invalid_command"}};
    json response = cameraInterface->handleCommand(command);

    EXPECT_TRUE(response.is_object());
    EXPECT_TRUE(response.contains("status"));
    EXPECT_EQ(response["status"], "ERROR");
}

// ============================================================================
// Integration Tests
// ============================================================================

TEST_F(CameraInterfaceTest, FullWorkflow_InitStartStopCheck) {
    // Initialize camera
    json initResponse = cameraInterface->initCamera();
    EXPECT_EQ(initResponse["status"], "OK");

    // Check status after init
    json statusResponse = cameraInterface->getStatusCheck();
    EXPECT_EQ(statusResponse["camera_status"], "active");
    EXPECT_EQ(statusResponse["streaming"], "false");

    // Start streaming
    json startCommand = {{"command", "start_stream"}};
    json startResponse = cameraInterface->handleCommand(startCommand);
    EXPECT_TRUE(startResponse.contains("status"));

    // Check status after start
    statusResponse = cameraInterface->getStatusCheck();
    EXPECT_EQ(statusResponse["camera_status"], "active");
    EXPECT_EQ(statusResponse["streaming"], "true");

    // Stop streaming
    json stopCommand = {{"command", "stop_stream"}};
    json stopResponse = cameraInterface->handleCommand(stopCommand);
    EXPECT_TRUE(stopResponse.contains("status"));

    // Check status after stop
    statusResponse = cameraInterface->getStatusCheck();
    EXPECT_EQ(statusResponse["camera_status"], "active");
    EXPECT_EQ(statusResponse["streaming"], "false");
}
