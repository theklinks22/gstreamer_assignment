#pragma once

#include <string>

namespace camera_service {

class GStreamerInterface {
   public:
    virtual ~GStreamerInterface() = default;

    virtual bool startRTSPServer(const std::string& port) = 0;
    virtual std::string startStream() = 0;
    virtual std::string getStreamingEndpoint() const = 0;
    virtual void stopStream() = 0;
};

}  // namespace camera_service
