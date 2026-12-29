cmake_minimum_required(VERSION 3.16)
project(GhostLink VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt6 6.2 REQUIRED COMPONENTS Core Gui Widgets Network)
find_package(Qt6 QUIET COMPONENTS Test)
set(CMAKE_AUTOMOC ON)

# Pure logic (parsing, profile validation, locations) — no GUI, unit tested.
add_library(ghostlink_core STATIC
    src/core/Countries.cpp
    src/core/Locations.cpp
    src/core/NmParse.cpp
    src/core/Ovpn.cpp
)
target_include_directories(ghostlink_core PUBLIC src)
target_link_libraries(ghostlink_core PUBLIC Qt6::Core)

add_executable(ghostlink
    src/main.cpp
    # application state
    src/app/Autostart.cpp
    src/app/ConnectionManager.cpp
    src/app/Settings.cpp
    # system services (nmcli, cyberghostvpn, public IP)
    src/services/CgCatalog.cpp
    src/services/NmController.cpp
    src/services/PublicIpService.cpp
    # widgets
    src/ui/AppIcon.cpp
    src/ui/CredentialsDialog.cpp
    src/ui/DialogParts.cpp
    src/ui/Html.cpp
    src/ui/LocationList.cpp
    src/ui/LocationRow.cpp
    src/ui/MainWindow.cpp
    src/ui/PowerButton.cpp
    src/ui/SettingsDialog.cpp
    src/ui/StatusCard.cpp
    src/ui/Theme.cpp
    src/ui/TrayController.cpp
)
target_compile_definitions(ghostlink PRIVATE GHOSTLINK_VERSION="${PROJECT_VERSION}")
target_link_libraries(ghostlink PRIVATE ghostlink_core Qt6::Widgets Qt6::Network)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(ghostlink PRIVATE -Wall -Wextra)
    target_compile_options(ghostlink_core PRIVATE -Wall -Wextra)
endif()

include(GNUInstallDirs)
install(TARGETS ghostlink RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
# The launcher points at the installed binary by its full path, so it works
# even when the install folder is not in the desktop session's PATH.
set(GHOSTLINK_EXEC "${CMAKE_INSTALL_FULL_BINDIR}/ghostlink")
configure_file(data/io.github.lluyssen.GhostLink.desktop.in
               ${CMAKE_CURRENT_BINARY_DIR}/io.github.lluyssen.GhostLink.desktop @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/io.github.lluyssen.GhostLink.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES data/ghostlink.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)

if(Qt6Test_FOUND)
    enable_testing()
    add_executable(ghostlink_tests tests/test_core.cpp)
    target_link_libraries(ghostlink_tests PRIVATE ghostlink_core Qt6::Test)
    add_test(NAME ghostlink_tests COMMAND ghostlink_tests)
endif()
