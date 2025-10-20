#pragma once

#include <nlohmann/json.hpp>
#include <string>

#include "HttpClientInterface.hpp"

using json = nlohmann::json;

namespace common {

/**
 * @brief Concrete HTTP client implementation for sending JSON POST requests.
 */
class HttpClient : public HttpClientInterface {
   public:
    /**
     * @brief Construct a new HttpClient object.
     */
    HttpClient();

    /**
     * @brief Destroy the HttpClient object.
     */
    ~HttpClient();

    /**
     * @brief Sends an HTTP POST request to the specified URL with the given JSON payload.
     * @param url The target URL.
     * @param payload The JSON payload to send in the request body.
     * @return json The JSON response received from the server.
     * @throws std::runtime_error on network or JSON parsing errors.
     */
    json postRequest(const std::string& url, const json& payload) override;

    /**
     * @brief Callback for writing received data from CURL.
     * @param contents Pointer to the received data.
     * @param size Size of each data element.
     * @param nmemb Number of data elements.
     * @param userp Pointer to the user data (std::string*).
     * @return The number of bytes processed.
     */
    static size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp);
};

}  // namespace common