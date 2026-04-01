cmake_minimum_required(VERSION 3.16)
project(hello-bare-qt LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Quick Qml)

# ── bare-sdk location ─────────────────────────────────────────────────────────
if(NOT DEFINED BARE_SDK_DIR)
    if(DEFINED ENV{BARE_SDK_DIR})
        set(BARE_SDK_DIR "$ENV{BARE_SDK_DIR}")
    else()
        set(BARE_SDK_DIR "${CMAKE_SOURCE_DIR}/bare-sdk")
    endif()
endif()

message(STATUS "bare-sdk: ${BARE_SDK_DIR}")

if(NOT EXISTS "${BARE_SDK_DIR}/include/worklet.h")
    message(FATAL_ERROR
        "\nbare-sdk not found at: ${BARE_SDK_DIR}\n"
        "Run ./setup.sh first, or set BARE_SDK_DIR.\n"
    )
endif()

# ── Executable ────────────────────────────────────────────────────────────────
add_executable(hello-bare-qt
    src/main.cpp
    src/BareWorklet.h
    src/BareWorklet.cpp
    src/BareIPC.h
    src/BareIPC.cpp
    src/BareWorker.h
    src/BareWorker.cpp
    src/qml.qrc
)

target_include_directories(hello-bare-qt PRIVATE
    ${BARE_SDK_DIR}/include
    ${BARE_SDK_DIR}/include/linux
    ${BARE_SDK_DIR}/include/posix
    src/
)

target_link_libraries(hello-bare-qt PRIVATE
    Qt6::Core Qt6::Widgets Qt6::Quick Qt6::Qml
    ${BARE_SDK_DIR}/lib/libbare-kit.so
    -L${BARE_SDK_DIR}/lib -luv
    pthread dl m stdc++
)

set_target_properties(hello-bare-qt PROPERTIES
    BUILD_RPATH   "${BARE_SDK_DIR}/lib"
    INSTALL_RPATH "${BARE_SDK_DIR}/lib"
)

add_custom_command(TARGET hello-bare-qt POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/js
        $<TARGET_FILE_DIR:hello-bare-qt>/js
    COMMENT "Copying js/ to build dir"
)
