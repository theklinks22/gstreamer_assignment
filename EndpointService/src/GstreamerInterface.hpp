#pragma once

#include <functional>
#include <string>

namespace endpoint_service {

class GStreamerInterface {
   public:
    virtual ~GStreamerInterface() = default;

    virtual void setStopCallback(std::function<void()> callback) = 0;
    virtual bool playVideo(const std::string& videoUri) = 0;
    virtual bool stopVideo() = 0;
    virtual bool isStreaming() const = 0;
};

}  // namespace endpoint_service