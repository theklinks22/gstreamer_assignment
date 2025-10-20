add_library(EndpointServiceLib STATIC
    src/Gstreamer.cpp
    src/StreamHandler.cpp
    src/SocketServer.cpp
)

target_link_libraries(EndpointServiceLib
    common
    ${GSTREAMER_LIBRARIES}
    ${GSTREAMER_RTSP_SERVER_LIBRARIES}
    pthread
)

target_include_directories(EndpointServiceLib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/external
    ${GSTREAMER_INCLUDE_DIRS}
    ${GSTREAMER_RTSP_SERVER_INCLUDE_DIRS}
)

target_compile_options(EndpointServiceLib PUBLIC
    ${GSTREAMER_CFLAGS_OTHER}
    ${GSTREAMER_RTSP_SERVER_CFLAGS_OTHER}
)

add_executable(EndpointService
    src/main.cpp
)

target_link_libraries(EndpointService
    EndpointServiceLib
)

enable_testing()
add_subdirectory(tests)