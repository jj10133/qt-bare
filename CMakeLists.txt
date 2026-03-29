cmake_minimum_required(VERSION 3.16)
project(hello-bare-qt LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets)

# ── bare-kit paths ────────────────────────────────────────────────────────────
if(NOT DEFINED BARE_KIT_DIR)
    set(BARE_KIT_DIR "/home/joker/Desktop/bare-kit")
endif()

set(BARE_DEPS "${BARE_KIT_DIR}/build/_deps")
set(BARE_KIT_LIB "${BARE_KIT_DIR}/build/linux/libbare-kit.so")
set(BARE_UV_DIR  "${BARE_DEPS}/github+libuv+libuv-build")

add_executable(hello-bare-qt
    main.cpp
    mainwindow.h
    mainwindow.cpp
    bareworker.h
    bareworker.cpp
)

target_include_directories(hello-bare-qt PRIVATE
    # bare-kit shared headers (worklet.h, ipc.h)
    ${BARE_KIT_DIR}/shared
    # bare-kit linux-specific ipc header
    ${BARE_KIT_DIR}/shared/linux
    # bare core headers
    ${BARE_DEPS}/github+holepunchto+bare-src/include
    # libjs header
    ${BARE_DEPS}/github+holepunchto+libjs-src/include
    # libuv header
    ${BARE_DEPS}/github+libuv+libuv-src/include
    # libutf header
    ${BARE_DEPS}/github+holepunchto+libutf-src/include
)

target_link_libraries(hello-bare-qt PRIVATE
    Qt6::Core
    Qt6::Widgets
    ${BARE_KIT_LIB}
    -L${BARE_UV_DIR} -luv
    pthread dl m stdc++
)

# Embed rpath so the binary finds the .so files at runtime
set_target_properties(hello-bare-qt PROPERTIES
    BUILD_RPATH  "${BARE_KIT_DIR}/build/linux:${BARE_UV_DIR}"
    INSTALL_RPATH "${BARE_KIT_DIR}/build/linux:${BARE_UV_DIR}"
)

# Copy app.js next to the executable after build
add_custom_command(TARGET hello-bare-qt POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/app.js
        $<TARGET_FILE_DIR:hello-bare-qt>/app.js
    COMMENT "Copying app.js to build dir"
)
