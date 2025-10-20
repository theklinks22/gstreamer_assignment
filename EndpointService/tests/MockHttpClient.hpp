#pragma once

#include <gmock/gmock.h>

#include <nlohmann/json.hpp>

#include "HttpClientInterface.hpp"

using json = nlohmann::json;

namespace common {

class MockHttpClient : public HttpClientInterface {
   public:
    MockHttpClient() {
        json defaultResponse = {{"status", "OK"}};
        ON_CALL(*this, postRequest(::testing::_, ::testing::_))
            .WillByDefault(::testing::Return(defaultResponse));
    }
    virtual ~MockHttpClient() = default;

    MOCK_METHOD(json, postRequest, (const std::string& url, const json& payload), (override));
};

}  // namespace common
