#include <gmock/gmock-actions.h>
#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <memory>

#include "MockGstreamer.hpp"
#include "MockHttpClient.hpp"
#include "StreamHandler.hpp"

using namespace endpoint_service;
using ::testing::_;
using ::testing::Return;
using json = nlohmann::json;

class StreamHandlerTest : public ::testing::Test {
   protected:
    void SetUp() override {
        mockGStreamer = std::make_unique<MockGStreamer>();
        mockHttpClient = std::make_unique<common::MockHttpClient>();

        // Keep raw pointers for test expectations
        mockGStreamerPtr = mockGStreamer.get();
        mockHttpClientPtr = mockHttpClient.get();

        // Set up expectation for setStopCallback BEFORE creating StreamHandler
        EXPECT_CALL(*mockGStreamerPtr, setStopCallback(_)).Times(1);

        // Create StreamHandler with mocked dependencies
        streamHandler = std::make_unique<StreamHandler>(
            "http://test-camera-api.com", std::move(mockGStreamer), std::move(mockHttpClient));
    }

    std::unique_ptr<StreamHandler> streamHandler;
    std::unique_ptr<MockGStreamer> mockGStreamer;
    std::unique_ptr<common::MockHttpClient> mockHttpClient;

    // Raw pointers for setting expectations (valid until test ends)
    MockGStreamer* mockGStreamerPtr;
    common::MockHttpClient* mockHttpClientPtr;
};

TEST_F(StreamHandlerTest, ConstructorSetsUpStopCallback) {
    // Just verify the StreamHandler was created successfully
    EXPECT_NE(streamHandler, nullptr);
}

TEST_F(StreamHandlerTest, StreamVideoCallsPlayVideo) {
    // Setup mock responses with correct data types
    json statusResponse = {
        {"status", "OK"},  // responseOk() expects "OK", not "success"
        {"camera_status", "active"},
        {"streaming", "true"}  // String "true", not boolean
    };

    json enableResponse = {{"status", "OK"},  // responseOk() expects "OK", not "success"
                           {"stream_url", "rtsp://test-stream-url"}};

    // Expect HTTP calls
    EXPECT_CALL(*mockHttpClientPtr, postRequest(_, _))
        .WillOnce(Return(statusResponse))   // getCameraStatus call
        .WillOnce(Return(enableResponse));  // enableCameraStream call

    // Expect GStreamer calls
    EXPECT_CALL(*mockGStreamerPtr, playVideo("rtsp://test-stream-url")).WillOnce(Return(true));
    EXPECT_CALL(*mockGStreamerPtr, isStreaming()).WillOnce(Return(true));

    // Execute test
    json result = streamHandler->streamVideo();

    // Verify result
    EXPECT_TRUE(result.contains("success"));
    EXPECT_EQ(result["success"], "Video is playing");
}

TEST_F(StreamHandlerTest, StreamVideoReturnsErrorOnGStreamerFailure) {
    // Setup mock responses with correct data types
    json statusResponse = {{"status", "OK"}, {"camera_status", "active"}, {"streaming", "true"}};

    json enableResponse = {{"status", "OK"}, {"stream_url", "rtsp://test-stream-url"}};

    // Expect HTTP calls
    EXPECT_CALL(*mockHttpClientPtr, postRequest(_, _))
        .WillOnce(Return(statusResponse))   // getCameraStatus call
        .WillOnce(Return(enableResponse));  // enableCameraStream call

    // Expect GStreamer call to fail
    EXPECT_CALL(*mockGStreamerPtr, playVideo("rtsp://test-stream-url")).WillOnce(Return(false));

    // Execute test
    json result = streamHandler->streamVideo();

    // Verify result
    EXPECT_TRUE(result.contains("error"));
    EXPECT_EQ(result["error"], "Failed to start video stream");
}

TEST_F(StreamHandlerTest, StreamVideoReturnsErrorWhenStreamingVerificationFails) {
    // Setup mock responses with correct data types
    json statusResponse = {{"status", "OK"}, {"camera_status", "active"}, {"streaming", "true"}};

    json enableResponse = {{"status", "OK"}, {"stream_url", "rtsp://test-stream-url"}};

    // Expect HTTP calls
    EXPECT_CALL(*mockHttpClientPtr, postRequest(_, _))
        .WillOnce(Return(statusResponse))   // getCameraStatus call
        .WillOnce(Return(enableResponse));  // enableCameraStream call

    // Expect GStreamer calls - playVideo succeeds but isStreaming returns false (connection
    // denied/failed)
    EXPECT_CALL(*mockGStreamerPtr, playVideo("rtsp://test-stream-url")).WillOnce(Return(true));
    EXPECT_CALL(*mockGStreamerPtr, isStreaming()).WillOnce(Return(false));

    // Execute test
    json result = streamHandler->streamVideo();

    // Verify result
    EXPECT_TRUE(result.contains("error"));
    EXPECT_EQ(result["error"], "GStreamer is not streaming");
}

TEST_F(StreamHandlerTest, StopVideoCallsGStreamerStop) {
    // Expect GStreamer stop call
    EXPECT_CALL(*mockGStreamerPtr, stopVideo()).WillOnce(Return(true));

    // Execute test
    json result = streamHandler->stopVideo();

    // Verify result
    EXPECT_TRUE(result.contains("success"));
    EXPECT_EQ(result["success"], "Video stream stopped successfully");
}

TEST_F(StreamHandlerTest, StopVideoReturnsErrorOnGStreamerFailure) {
    // Expect GStreamer stop call to fail
    EXPECT_CALL(*mockGStreamerPtr, stopVideo()).WillOnce(Return(false));

    // Execute test
    json result = streamHandler->stopVideo();

    // Verify result
    EXPECT_TRUE(result.contains("error"));
    EXPECT_EQ(result["error"], "Failed to stop video stream");
}

TEST_F(StreamHandlerTest, HandleInitCommandReturnsTrueOnSuccess) {
    json command = {{"command", "init"}};
    json response = {{"status", "OK"}};
    EXPECT_CALL(*mockHttpClientPtr, postRequest(_, _)).WillOnce(Return(response));

    json result = streamHandler->handleCommand(command);
    EXPECT_TRUE(result.contains("success"));
    EXPECT_EQ(result["success"], "Remote camera initialized");
}

TEST_F(StreamHandlerTest, HandleInitCommandReturnsFalseOnFailure) {
    json command = {{"command", "init"}};
    json response = {{"status", "FAIL"}};
    EXPECT_CALL(*mockHttpClientPtr, postRequest(_, _)).WillOnce(Return(response));

    json result = streamHandler->handleCommand(command);
    EXPECT_TRUE(result.contains("error"));
    EXPECT_EQ(result["error"], "Failed to initialize remote camera");
}

TEST_F(StreamHandlerTest, HandlePlayCommandReturnsFalseIfCameraInactive) {
    json command = {{"command", "play"}};
    json status = {{"camera_status", "inactive"}, {"streaming", "true"}};
    json response = {{"status", "OK"}, {"camera_status", "inactive"}, {"streaming", "true"}};
    EXPECT_CALL(*mockHttpClientPtr, postRequest(_, _)).WillOnce(Return(response));

    json result = streamHandler->handleCommand(command);
    EXPECT_TRUE(result.contains("error"));
    EXPECT_EQ(result["error"], "Camera is not active");
}

TEST_F(StreamHandlerTest, HandlePlayCommandReturnsFalseIfNotStreaming) {
    json command = {{"command", "play"}};
    json response = {{"status", "OK"}, {"camera_status", "active"}, {"streaming", "false"}};
    EXPECT_CALL(*mockHttpClientPtr, postRequest(_, _)).WillOnce(Return(response));

    json result = streamHandler->handleCommand(command);
    EXPECT_TRUE(result.contains("error"));
    EXPECT_EQ(result["error"], "Camera is not streaming");
}

TEST_F(StreamHandlerTest, HandlePlayCommandReturnsFalseIfEnableCameraStreamFails) {
    json command = {{"command", "play"}};
    json statusResponse = {{"status", "OK"}, {"camera_status", "active"}, {"streaming", "true"}};
    json failResponse = {{"status", "FAIL"}};
    EXPECT_CALL(*mockHttpClientPtr, postRequest(_, _))
        .WillOnce(Return(statusResponse))  // getCameraStatus
        .WillOnce(Return(failResponse));   // enableCameraStream

    json result = streamHandler->handleCommand(command);
    EXPECT_TRUE(result.contains("error"));
    EXPECT_EQ(result["error"], "Failed to enable camera stream");
}

TEST_F(StreamHandlerTest, HandlePlayCommandReturnsTrueIfAllOk) {
    json command = {{"command", "play"}};
    json statusResponse = {{"status", "OK"}, {"camera_status", "active"}, {"streaming", "true"}};
    json enableResponse = {{"status", "OK"}, {"stream_url", "rtsp://test"}};
    EXPECT_CALL(*mockHttpClientPtr, postRequest(_, _))
        .WillOnce(Return(statusResponse))   // getCameraStatus
        .WillOnce(Return(enableResponse));  // enableCameraStream
    EXPECT_CALL(*mockGStreamerPtr, playVideo("rtsp://test")).WillOnce(Return(true));
    EXPECT_CALL(*mockGStreamerPtr, isStreaming()).WillOnce(Return(true));

    json result = streamHandler->handleCommand(command);
    EXPECT_TRUE(result.contains("success"));
    EXPECT_EQ(result["success"], "Video is playing");
}

TEST_F(StreamHandlerTest, HandleStopCommandCallsStopVideo) {
    json command = {{"command", "stop"}};
    EXPECT_CALL(*mockGStreamerPtr, stopVideo()).WillOnce(Return(true));

    json result = streamHandler->handleCommand(command);
    EXPECT_TRUE(result.contains("success"));
    EXPECT_EQ(result["success"], "Video stream stopped successfully");
}

TEST_F(StreamHandlerTest, HandleEnableCommandReturnsTrueIfStreamEnabled) {
    json command = {{"command", "enable"}};
    json response = {{"status", "OK"}, {"stream_url", "rtsp://test"}};
    EXPECT_CALL(*mockHttpClientPtr, postRequest(_, _)).WillOnce(Return(response));

    json result = streamHandler->handleCommand(command);
    EXPECT_TRUE(result.contains("success"));
    EXPECT_EQ(result["success"], "Camera stream enabled at rtsp://test");
}

TEST_F(StreamHandlerTest, HandleEnableCommandReturnsFalseIfStreamNotEnabled) {
    json command = {{"command", "enable"}};
    json response = {{"status", "FAIL"}};
    EXPECT_CALL(*mockHttpClientPtr, postRequest(_, _)).WillOnce(Return(response));

    json result = streamHandler->handleCommand(command);
    EXPECT_TRUE(result.contains("error"));
    EXPECT_EQ(result["error"], "Failed to enable camera stream");
}

TEST_F(StreamHandlerTest, HandleDisableCommandReturnsTrueOnSuccess) {
    json command = {{"command", "disable"}};
    json response = {{"status", "OK"}};
    EXPECT_CALL(*mockHttpClientPtr, postRequest(_, _)).WillOnce(Return(response));

    json result = streamHandler->handleCommand(command);
    EXPECT_TRUE(result.contains("success"));
    EXPECT_EQ(result["success"], "Camera stream disabled successfully");
}

TEST_F(StreamHandlerTest, HandleDisableCommandReturnsFalseOnFailure) {
    json command = {{"command", "disable"}};
    json response = {{"status", "FAIL"}};
    EXPECT_CALL(*mockHttpClientPtr, postRequest(_, _)).WillOnce(Return(response));

    json result = streamHandler->handleCommand(command);
    EXPECT_TRUE(result.contains("error"));
    EXPECT_EQ(result["error"], "Failed to disable camera stream");
}

TEST_F(StreamHandlerTest, HandleStatusCommandReturnsTrue) {
    json command = {{"command", "status"}};
    json response = {{"status", "OK"}, {"camera_status", "active"}, {"streaming", "true"}};
    EXPECT_CALL(*mockHttpClientPtr, postRequest(_, _)).WillOnce(Return(response));

    json result = streamHandler->handleCommand(command);
    EXPECT_TRUE(result.contains("success"));
    // The success message should contain the camera status dump
    EXPECT_TRUE(result["success"].get<std::string>().find("Camera status:") != std::string::npos);
}

TEST_F(StreamHandlerTest, HandleUnknownCommandReturnsFalse) {
    json command = {{"command", "unknown"}};

    json result = streamHandler->handleCommand(command);
    EXPECT_TRUE(result.contains("error"));
    EXPECT_EQ(result["error"], "Unknown command");
}

TEST_F(StreamHandlerTest, HandleCommandWithoutCommandKeyReturnsFalse) {
    json command = {{"foo", "bar"}};

    json result = streamHandler->handleCommand(command);
    EXPECT_TRUE(result.contains("error"));
    EXPECT_EQ(result["error"], "Unknown command");
}