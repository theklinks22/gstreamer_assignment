#pragma once

#include <gmock/gmock.h>

#include "GStreamerInterface.hpp"

namespace camera_service {

class MockGStreamer : public GStreamerInterface {
   public:
    MockGStreamer() {
        // Default implementations that return success values
        ON_CALL(*this, startRTSPServer(::testing::_)).WillByDefault(::testing::Return(true));
        ON_CALL(*this, startStream())
            .WillByDefault(::testing::Return("rtsp://localhost:8554/stream"));
        ON_CALL(*this, getStreamingEndpoint())
            .WillByDefault(::testing::Return("rtsp://localhost:8554/stream"));
    }
    virtual ~MockGStreamer() = default;

    MOCK_METHOD(bool, startRTSPServer, (const std::string& port), (override));
    MOCK_METHOD(std::string, startStream, (), (override));
    MOCK_METHOD(std::string, getStreamingEndpoint, (), (const, override));
    MOCK_METHOD(void, stopStream, (), (override));
};

}  // namespace camera_service
