add_executable(HttpClientTests 
    test_httpclient.cpp
)

target_link_libraries(HttpClientTests PRIVATE     
    common
    ${GTEST_MAIN_TARGET}
    ${GMOCK_TARGET}
)

include(GoogleTest)
gtest_discover_tests(HttpClientTests)

add_test(NAME HttpClientTests COMMAND HttpClientTests)