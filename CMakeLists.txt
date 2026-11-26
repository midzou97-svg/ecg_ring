cmake_minimum_required(VERSION 3.19)
project(untitled LANGUAGES CXX)
set(QCUSTOMPLOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/qcustomplot")
find_package(Qt6 6.5 REQUIRED COMPONENTS
    Core
    Widgets
    Bluetooth
    SerialPort
    PrintSupport
)

qt_standard_project_setup()

qt_add_executable(untitled
    WIN32 MACOSX_BUNDLE
    main.cpp
    src/ringprotocol.h
    src/ringprotocol.cpp
    src/ringconnection.h
    src/ringconnection.cpp
    src/ecgplotwidget.h
    src/ecgplotwidget.cpp

    ${QCUSTOMPLOT_DIR}/qcustomplot.h
    ${QCUSTOMPLOT_DIR}/qcustomplot.cpp
)
target_include_directories(untitled PRIVATE
    src
    ${QCUSTOMPLOT_DIR}
)
target_link_libraries(untitled
    PRIVATE
        Qt6::Core
        Qt6::Widgets
        Qt6::Bluetooth
        Qt6::SerialPort
        Qt6::PrintSupport
)

install(TARGETS untitled
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET untitled
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)

install(SCRIPT ${deploy_script})