cmake_minimum_required(VERSION 3.24)
project(NEXUS_Explorer VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets)

qt_add_executable(NEXUS-Explorer WIN32
    src/main.cpp
    src/MainWindow.cpp
    src/MainWindow.h
    src/FileOperations.cpp
    src/FileOperations.h
    src/CopyWorker.cpp
    src/CopyWorker.h
    src/HashWorker.cpp
    src/HashWorker.h
    src/MoveWorker.cpp
    src/MoveWorker.h
    src/FileOperationQueue.cpp
    src/FileOperationQueue.h
)

target_link_libraries(NEXUS-Explorer PRIVATE Qt6::Widgets)
target_include_directories(NEXUS-Explorer PRIVATE src)

if(MSVC)
    target_compile_options(NEXUS-Explorer PRIVATE /W4 /permissive-)
else()
    target_compile_options(NEXUS-Explorer PRIVATE -Wall -Wextra -Wpedantic)
endif()

install(TARGETS NEXUS-Explorer RUNTIME DESTINATION bin)

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 6.5 REQUIRED COMPONENTS Test)
    qt_add_executable(tst_FileOperations
        tests/tst_FileOperations.cpp
        src/FileOperations.cpp
        src/FileOperations.h
    )
    target_link_libraries(tst_FileOperations PRIVATE Qt6::Test Qt6::Widgets)
    target_include_directories(tst_FileOperations PRIVATE src)
    add_test(NAME FileOperations COMMAND tst_FileOperations)

    qt_add_executable(tst_MainWindow
        tests/tst_MainWindow.cpp
        src/MainWindow.cpp
        src/MainWindow.h
        src/FileOperations.cpp
        src/FileOperations.h
        src/CopyWorker.cpp
        src/CopyWorker.h
        src/HashWorker.cpp
        src/HashWorker.h
        src/MoveWorker.cpp
        src/MoveWorker.h
        src/FileOperationQueue.cpp
        src/FileOperationQueue.h
    )
    target_link_libraries(tst_MainWindow PRIVATE Qt6::Test Qt6::Widgets)
    target_include_directories(tst_MainWindow PRIVATE src)
    add_test(NAME MainWindow COMMAND tst_MainWindow)
    set_tests_properties(MainWindow PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
