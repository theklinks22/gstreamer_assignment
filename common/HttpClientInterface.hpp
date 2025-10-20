#pragma once

#include <nlohmann/json.hpp>
#include <string>

using json = nlohmann::json;

namespace common {

/**
 * @brief Interface for an HTTP client capable of sending POST requests.
 *
 * This interface defines a contract for HTTP clients that can send POST requests
 * with a JSON payload and receive a JSON response.
 */
class HttpClientInterface {
   public:
    virtual ~HttpClientInterface() = default;

    /**
     * @brief Sends an HTTP POST request to the specified URL with the given JSON payload.
     *
     * @param url The target URL to which the POST request will be sent.
     * @param payload The JSON object to be included in the body of the POST request.
     * @return json The JSON response received from the server.
     *
     * @throws std::exception Implementations may throw exceptions on network or parsing errors.
     */
    virtual json postRequest(const std::string& url, const json& payload) = 0;
};

}  // namespace common
