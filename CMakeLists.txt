cmake_minimum_required(VERSION 3.20)

project(DiskGuard VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_TESTING "Build tests" ON)
option(DISKGUARD_BUILD_QT "Require and build the Qt 6 Widgets UI" ON)

add_library(diskguard_core
    src/core/models/FileRecord.cpp
    src/core/scanner/FileScanner.cpp
    src/core/analyzer/FileAnalyzer.cpp
    src/infrastructure/export/ResultExporter.cpp
)

target_include_directories(diskguard_core PUBLIC src)

if(DISKGUARD_BUILD_QT)
    find_package(Qt6 REQUIRED COMPONENTS Widgets)
    set(CMAKE_AUTOMOC ON)
    add_executable(DiskGuard
        src/main.cpp
        src/ui/MainWindow.cpp
        src/ui/ScanWorker.cpp
        src/ui/UsageChartsWidget.cpp
        src/ui/MainWindow.h
        src/ui/ScanWorker.h
    )
    target_compile_definitions(DiskGuard PRIVATE DISKGUARD_QT_AVAILABLE)
    target_link_libraries(DiskGuard PRIVATE diskguard_core Qt6::Widgets)
else()
    add_executable(DiskGuard src/main.cpp)
    target_link_libraries(DiskGuard PRIVATE diskguard_core)
endif()

if(BUILD_TESTING)
    enable_testing()

    find_package(GTest QUIET)
    if(NOT GTest_FOUND)
        include(FetchContent)
        FetchContent_Declare(
            googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
            URL_HASH SHA256=F179EC217F9B3B3F3C6E8B02D3E7EDA997B49E4CE26D6B235C9053BEC9C0BF9F
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        )
        FetchContent_MakeAvailable(googletest)
    endif()

    add_executable(diskguard_tests
        tests/unit/FileScannerTests.cpp
        tests/unit/FileAnalyzerTests.cpp
        tests/unit/ResultExporterTests.cpp
    )
    target_link_libraries(diskguard_tests PRIVATE diskguard_core GTest::gtest GTest::gtest_main)
    add_test(NAME diskguard_tests COMMAND diskguard_tests)
endif()
