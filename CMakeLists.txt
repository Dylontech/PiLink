cmake_minimum_required(VERSION 3.25)
project(PiLink VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
include(CTest)
find_package(Qt6 6.5 REQUIRED COMPONENTS Quick QuickControls2 Network DBus Concurrent Svg)
find_package(PkgConfig REQUIRED)
pkg_check_modules(UDEV REQUIRED IMPORTED_TARGET libudev)
pkg_check_modules(SSH REQUIRED IMPORTED_TARGET libssh)
pkg_check_modules(XKB REQUIRED IMPORTED_TARGET xkbcommon)
find_path(VNC_INCLUDE rfb/rfbclient.h REQUIRED)
find_library(VNC_CLIENT vncclient REQUIRED)
qt_standard_project_setup(REQUIRES 6.5)

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS remote/bootstrap/inspect.sh remote/scripts/start-wayvnc.sh)
file(READ remote/bootstrap/inspect.sh INSPECT_SCRIPT)
file(READ remote/scripts/start-wayvnc.sh WAYVNC_SCRIPT)
configure_file(src/ssh/Inspect.h.in Inspect.h @ONLY)
add_library(pilink_core STATIC
    src/ssh/SSHManager.cpp
    src/connection/ConnectionManager.cpp
    src/ssh/SSHTunnelManager.cpp
    src/vnc/DisplayBuffer.cpp
    src/vnc/VNCClient.cpp
    src/vnc/FramebufferRenderer.cpp
    src/input/InputManager.cpp
    src/devices/DeviceManager.cpp
    src/devices/UsbDetector.cpp
    src/network/LinkDiscovery.cpp
    src/network/NetworkManagerAdapter.cpp
)
target_include_directories(pilink_core PUBLIC src PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_include_directories(pilink_core SYSTEM PRIVATE ${VNC_INCLUDE})
target_link_libraries(pilink_core PUBLIC Qt6::Quick Qt6::Network PkgConfig::SSH PRIVATE
    Qt6::Concurrent Qt6::DBus PkgConfig::UDEV PkgConfig::XKB ${VNC_CLIENT} resolv)
target_compile_options(pilink_core PRIVATE -Wall -Wextra -Wpedantic)
qt_add_executable(pilink src/main.cpp)
target_link_libraries(pilink PRIVATE pilink_core Qt6::QuickControls2 Qt6::Svg)
file(GLOB_RECURSE UI_FILES CONFIGURE_DEPENDS qml/*.qml resources/icons/*.svg)
qt_add_resources(pilink ui PREFIX "/" BASE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${UI_FILES})
install(TARGETS pilink RUNTIME DESTINATION bin)

# Keep the portable release isolated from the current developer preset and RPATH.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR STREQUAL "x86_64")
    set(portable_build "${CMAKE_CURRENT_BINARY_DIR}/appimage-release")
    add_custom_target(appimage
        COMMAND "${CMAKE_COMMAND}" -S "${CMAKE_CURRENT_SOURCE_DIR}" -B "${portable_build}"
            -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF -DCMAKE_SKIP_RPATH=ON
            "-DCMAKE_PREFIX_PATH=${CMAKE_PREFIX_PATH}" "-DVNC_INCLUDE=${VNC_INCLUDE}" "-DVNC_CLIENT=${VNC_CLIENT}"
        COMMAND "${CMAKE_COMMAND}" --build "${portable_build}" --target pilink --parallel 4
        COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/packaging/appimage/package.sh"
            "${portable_build}/pilink" "${VNC_CLIENT}" "${PROJECT_VERSION}" "$<TARGET_FILE:Qt6::qmake>"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        USES_TERMINAL VERBATIM)
endif()

if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_executable(unit_tests tests/unit/CoreTest.cpp)
    target_include_directories(unit_tests PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
    target_link_libraries(unit_tests PRIVATE pilink_core Qt6::Test)
    add_test(NAME core COMMAND unit_tests)
    add_executable(ui_tests tests/integration/UiTest.cpp)
    target_link_libraries(ui_tests PRIVATE pilink_core Qt6::Test Qt6::QuickControls2 Qt6::Svg)
    qt_add_resources(ui_tests ui PREFIX "/" BASE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${UI_FILES})
    add_test(NAME ui COMMAND ui_tests)
    add_test(NAME startup COMMAND pilink --smoke-test)
    set_tests_properties(startup ui PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_FORCE_STDERR_LOGGING=1" TIMEOUT 12)

    add_executable(transport_tests tests/integration/TransportTest.cpp)
    find_library(VNC_SERVER vncserver REQUIRED)
    target_include_directories(transport_tests SYSTEM PRIVATE ${VNC_INCLUDE})
    target_link_libraries(transport_tests PRIVATE pilink_core Qt6::Test ${VNC_SERVER})
    add_test(NAME loopback COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/loopback.sh $<TARGET_FILE:transport_tests>)
    set_tests_properties(loopback PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 40)
endif()
