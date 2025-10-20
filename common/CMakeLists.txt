find_package(spdlog REQUIRED)

add_library(common STATIC
    Logger.cpp 
    HttpClient.cpp
    UnixDomainSocketServer.cpp
)

target_link_libraries(common
    spdlog::spdlog
    curl
)

target_include_directories(common PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/external
)

enable_testing()
add_subdirectory(tests)
