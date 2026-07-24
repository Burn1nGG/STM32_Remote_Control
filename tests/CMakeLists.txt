if(TARGET Qt6::Test)
    set(TEST_COMMON_SOURCES
        ${CMAKE_SOURCE_DIR}/src/core/Variable.cpp
        ${CMAKE_SOURCE_DIR}/src/core/VariableTable.cpp
        ${CMAKE_SOURCE_DIR}/src/core/VariableManager.cpp
        ${CMAKE_SOURCE_DIR}/src/core/VariableModel.cpp
        ${CMAKE_SOURCE_DIR}/src/network/Crc16.cpp
        ${CMAKE_SOURCE_DIR}/src/network/PacketParser.cpp
        ${CMAKE_SOURCE_DIR}/src/network/PacketBuilder.cpp
        ${CMAKE_SOURCE_DIR}/src/network/TcpServer.cpp
        ${CMAKE_SOURCE_DIR}/src/logging/Logger.cpp
        ${CMAKE_SOURCE_DIR}/src/logging/SettingsManager.cpp
    )

    macro(add_qt_unit_test name source_file)
        add_executable(${name} ${source_file} ${TEST_COMMON_SOURCES})
        target_link_libraries(${name} PRIVATE Qt6::Core Qt6::Gui Qt6::Network Qt6::Test)
        add_test(NAME ${name} COMMAND ${name})
    endmacro()

    add_qt_unit_test(test_crc16 unit/test_crc16.cpp)
    add_qt_unit_test(test_packet_parser unit/test_packet_parser.cpp)
    add_qt_unit_test(test_packet_builder unit/test_packet_builder.cpp)
    add_qt_unit_test(test_variable_manager unit/test_variable_manager.cpp)
    add_qt_unit_test(test_tcp_server unit/test_tcp_server.cpp)
endif()
