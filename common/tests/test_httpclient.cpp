#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "HttpClient.hpp"

using json = nlohmann::json;

using namespace common;

TEST(HttpClientTest, WriteCallback_AppendsDataCorrectly) {
    HttpClient client;
    std::string buffer;
    const char testData[] = "Hello, World!";
    size_t size = 1;
    size_t nmemb = sizeof(testData) - 1;  // exclude null terminator

    size_t written = HttpClient::WriteCallback((void*)testData, size, nmemb, (void*)&buffer);

    EXPECT_EQ(written, nmemb);
    EXPECT_EQ(buffer, "Hello, World!");
}

TEST(HttpClientTest, WriteCallback_AppendsMultipleChunks) {
    HttpClient client;
    std::string buffer;
    const char chunk1[] = "Chunk1";
    const char chunk2[] = "Chunk2";

    HttpClient::WriteCallback((void*)chunk1, 1, sizeof(chunk1) - 1, (void*)&buffer);
    HttpClient::WriteCallback((void*)chunk2, 1, sizeof(chunk2) - 1, (void*)&buffer);

    EXPECT_EQ(buffer, "Chunk1Chunk2");
}

// This test may fail if httpbin.org is down or unreachable
TEST(HttpClientTest, PostJsonReturnsValidResponse) {
    common::HttpClient client;
    json payload = {{"test", "value"}};
    auto response = client.postRequest("https://httpbin.org/post", payload);

    // Check some known fields in the response
    ASSERT_TRUE(response.contains("json"));
    EXPECT_EQ(response["json"]["test"], "value");
    EXPECT_EQ(response["url"], "https://httpbin.org/post");
}

TEST(HttpClientTest, ThrowsOnInvalidUrl) {
    common::HttpClient client;
    json payload = {{"test", "value"}};
    EXPECT_THROW(client.postRequest("http://invalid.url.fake", payload), std::runtime_error);
}

TEST(HttpClientTest, ThrowsOnInvalidJsonResponse) {
    common::HttpClient client;
    // Send to an endpoint that doesn't return JSON
    // You can use https://www.google.com/ (returns HTML, not JSON)
    json payload = {};
    EXPECT_THROW(client.postRequest("https://www.google.com/", payload), std::runtime_error);
}