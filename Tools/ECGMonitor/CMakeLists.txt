cmake_minimum_required(VERSION 3.16)
project(ECGMonitor VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets SerialPort)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets SerialPort)

add_executable(ECGMonitor
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    src/ecgprotocol.cpp
    src/ecgprotocol.h
    src/ecgplot.cpp
    src/ecgplot.h
    src/heartrate.cpp
    src/heartrate.h
)

target_link_libraries(ECGMonitor PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::SerialPort
)

if(WIN32)
    set_target_properties(ECGMonitor PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(protocol_test tests/protocol_test.cpp src/ecgprotocol.cpp src/ecgprotocol.h)
    target_link_libraries(protocol_test PRIVATE Qt${QT_VERSION_MAJOR}::Core)
    add_test(NAME protocol_test COMMAND protocol_test)
endif()
