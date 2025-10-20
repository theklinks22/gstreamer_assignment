add_executable(EndpointServiceTests 
    test_streamhandler.cpp
    test_gstreamer_basic.cpp
    test_gstreamer_unit.cpp
)

target_link_libraries(EndpointServiceTests PRIVATE  
    EndpointServiceLib   
    ${GTEST_MAIN_TARGET}
    ${GMOCK_TARGET}
    common
)

target_include_directories(EndpointServiceTests PRIVATE
    ${CMAKE_SOURCE_DIR}/EndpointService/src
    ${CMAKE_SOURCE_DIR}/common
    ${CMAKE_SOURCE_DIR}/external
)

include(GoogleTest)
gtest_discover_tests(EndpointServiceTests)