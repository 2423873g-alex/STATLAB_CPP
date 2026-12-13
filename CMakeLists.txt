cmake_minimum_required(VERSION 3.16)

project(STATLAB_CPP VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Svg PrintSupport)

find_library(XLSXWRITER_LIBRARY NAMES xlsxwriter REQUIRED)

qt_standard_project_setup()

qt_add_executable(STATLAB_CPP
    main.cpp
)

target_link_libraries(STATLAB_CPP PRIVATE
    Qt6::Widgets
    Qt6::Svg
    Qt6::PrintSupport
    ${XLSXWRITER_LIBRARY}
)
