#pragma once

#include <gmock/gmock.h>

#include "GstreamerInterface.hpp"

namespace endpoint_service {

class MockGStreamer : public GStreamerInterface {
   public:
    MockGStreamer() {
        // Default implementations that return success values
        ON_CALL(*this, playVideo(::testing::_)).WillByDefault(::testing::Return(true));
        ON_CALL(*this, stopVideo()).WillByDefault(::testing::Return(true));
        ON_CALL(*this, isStreaming()).WillByDefault(::testing::Return(false));
    }
    virtual ~MockGStreamer() = default;

    MOCK_METHOD(void, setStopCallback, (std::function<void()> callback), (override));
    MOCK_METHOD(bool, playVideo, (const std::string& videoUri), (override));
    MOCK_METHOD(bool, stopVideo, (), (override));
    MOCK_METHOD(bool, isStreaming, (), (const, override));
};

}  // namespace endpoint_service
