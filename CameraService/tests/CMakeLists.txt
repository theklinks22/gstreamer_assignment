add_executable(CameraServiceTests 
    test_virtual_camera.cpp
    test_camera_interface.cpp
    test_camera_gstreamer.cpp
)

target_link_libraries(CameraServiceTests PRIVATE 
    CameraServiceLib 
    ${GTEST_MAIN_TARGET}
    ${GMOCK_TARGET}
)

add_test(NAME CameraServiceTests COMMAND CameraServiceTests)
