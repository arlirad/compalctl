cmake_minimum_required(VERSION 3.20)
project(compalctl VERSION 0.1.0 LANGUAGES CXX)

include(CTest)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(CURL REQUIRED)
find_package(yaml-cpp REQUIRED)

add_executable(compalctl
    src/main.cpp
    src/config.cpp
    src/json.cpp
    src/router_api.cpp
    src/validation.cpp
    src/verb/dhcp/dhcp.cpp
    src/verb/router.cpp
    src/verb/reboot.cpp
    src/verb/wlan.cpp
)
target_include_directories(compalctl PRIVATE src)
target_link_libraries(compalctl PRIVATE CURL::libcurl yaml-cpp::yaml-cpp)
target_compile_options(compalctl PRIVATE -Wall -Wextra -Wpedantic)
target_compile_definitions(compalctl PRIVATE COMPALCTL_VERSION="${PROJECT_VERSION}")

if(BUILD_TESTING)
    add_test(NAME compalctl_help COMMAND compalctl --help)
endif()

include(GNUInstallDirs)
install(TARGETS compalctl RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES config.example.yaml DESTINATION share/compalctl)
install(FILES completions/compalctl.bash
        DESTINATION ${CMAKE_INSTALL_DATADIR}/bash-completion/completions)
install(FILES completions/_compalctl
        DESTINATION ${CMAKE_INSTALL_DATADIR}/zsh/site-functions)
install(FILES docs/JSON.md docs/compalctl-output.schema.json
        DESTINATION ${CMAKE_INSTALL_DATADIR}/compalctl/docs)
