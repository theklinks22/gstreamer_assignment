add_library(CameraServiceLib STATIC
    src/VirtualCamera.cpp
    src/CameraInterface.cpp
    src/Gstreamer.cpp
    src/RestServer.cpp
)

target_link_libraries(CameraServiceLib
    common
    ${GSTREAMER_LIBRARIES}
    ${GSTREAMER_RTSP_SERVER_LIBRARIES}
    Boost::system
    Boost::thread
    pthread
)

target_include_directories(CameraServiceLib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/external
    ${GSTREAMER_INCLUDE_DIRS}
    ${GSTREAMER_RTSP_SERVER_INCLUDE_DIRS}
    ${Boost_INCLUDE_DIRS}
)

target_compile_options(CameraServiceLib PUBLIC
    ${GSTREAMER_CFLAGS_OTHER}
    ${GSTREAMER_RTSP_SERVER_CFLAGS_OTHER}
)

add_executable(CameraService
    src/main.cpp
)

target_link_libraries(CameraService
    CameraServiceLib
)

enable_testing()
add_subdirectory(tests)