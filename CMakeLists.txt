cmake_minimum_required(VERSION 3.16)

project(STM32RemoteControl
    VERSION 1.0.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Enable Qt MOC, UIC, and RCC automatic processing
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Find Qt6 components
find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Network
)

# Optional Qt6 Test component for automated testing
find_package(Qt6 OPTIONAL_COMPONENTS Test)

# Project Include Directories
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core
    ${CMAKE_CURRENT_SOURCE_DIR}/src/network
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui
    ${CMAKE_CURRENT_SOURCE_DIR}/src/logging
)

# Collect Source Files
set(CORE_SOURCES
    src/core/Variable.cpp
    src/core/VariableTable.cpp
    src/core/VariableManager.cpp
    src/core/VariableModel.cpp
)

set(NETWORK_SOURCES
    src/network/Crc16.cpp
    src/network/PacketParser.cpp
    src/network/PacketBuilder.cpp
    src/network/TcpServer.cpp
)

set(LOGGING_SOURCES
    src/logging/Logger.cpp
    src/logging/SettingsManager.cpp
)

set(UI_SOURCES
    src/ui/ConnectionPanel.cpp
    src/ui/VariableTableView.cpp
    src/ui/VariableEditor.cpp
    src/ui/LogViewer.cpp
    src/ui/MainWindow.cpp
)

# Main Executable Definition
add_executable(STM32RemoteControl
    WIN32
    src/main.cpp
    ${CORE_SOURCES}
    ${NETWORK_SOURCES}
    ${LOGGING_SOURCES}
    ${UI_SOURCES}
)

# Link Libraries
target_link_libraries(STM32RemoteControl
    PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        Qt6::Network
)

# Set Compiler Flags
if(MSVC)
    target_compile_options(STM32RemoteControl PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(STM32RemoteControl PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Enable Testing
enable_testing()
add_subdirectory(tests)
