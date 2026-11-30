cmake_minimum_required(VERSION 3.25)
project(hikup)

if(NOT CMAKE_BUILD_TYPE)
    message(STATUS "Setting default build type to Release")
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(HIKUP_STATIC "Build hikup statically" OFF)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -DHIKUP_DEBUG -Wall -Wextra -g -pedantic -Werror")
set(CMAKE_CXX_FLAGS_RELEASE  "${CMAKE_CXX_FLAGS_RELEASE} -Wall -Wextra -pedantic -Werror -O2")

# Check the flag status
if(HIKUP_STATIC)
    message(STATUS "Configuring for static build")

    # Disable shared libraries for dependencies
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

    # Example: Apply -static flag to GCC/Clang
    if(UNIX AND NOT APPLE)
        set(CMAKE_FIND_LIBRARY_SUFFIXES ".a")
        set(BUILD_SHARED_LIBS OFF)
        set(CMAKE_EXE_LINKER_FLAGS "-static")
    endif()

else()
    message(STATUS "Configuring for dynamic build")
endif()

option(HIKUP_BUILD_SERVER "Build hikup-server (needs libcurl)" ON)

find_package(OpenSSL REQUIRED)

file(GLOB_RECURSE HIKUP_SHARED_SOURCES CONFIGURE_DEPENDS src/shared/*.cpp src/shared/*.hpp)
file(GLOB_RECURSE HIKUP_CLIENT_SOURCES CONFIGURE_DEPENDS src/client/*.cpp src/shared/*.hpp)

add_executable(hikup ${HIKUP_CLIENT_SOURCES} ${HIKUP_SHARED_SOURCES})
target_link_libraries(hikup PRIVATE OpenSSL::SSL)

set(HIKUP_TARGETS hikup)

if(HIKUP_BUILD_SERVER)
    file(GLOB_RECURSE HIKUP_SERVER_SOURCES CONFIGURE_DEPENDS
            src/server/*.cpp src/server/*.hpp src/server/includes/*.c src/server/includes/*.h)
    add_executable(hikup-server ${HIKUP_SERVER_SOURCES} ${HIKUP_SHARED_SOURCES})

    find_package(CURL REQUIRED)   # server-side URL fetch for `hikup fetch`

    find_library(HIKUP_NGHTTP2_LIB nghttp2 REQUIRED)
    find_library(HIKUP_CARES_LIB cares REQUIRED)
    find_library(HIKUP_PSL_LIB psl REQUIRED)
    find_library(HIKUP_Z_LIB z REQUIRED)
    find_library(HIKUP_ZSTD_LIB zstd REQUIRED)
    find_library(HIKUP_BROTLIDEC_LIB brotlidec REQUIRED)
    find_library(HIKUP_BROTLICOMMON_LIB brotlicommon REQUIRED)
    find_library(HIKUP_IDN2_LIB idn2 REQUIRED)
    find_library(HIKUP_UNISTRING_LIB unistring REQUIRED)

    target_link_libraries(hikup-server PRIVATE
            OpenSSL::SSL
            CURL::libcurl
            ${HIKUP_NGHTTP2_LIB}
            ${HIKUP_CARES_LIB}
            ${HIKUP_PSL_LIB}
            ${HIKUP_Z_LIB}
            ${HIKUP_ZSTD_LIB}
            ${HIKUP_BROTLIDEC_LIB}
            ${HIKUP_BROTLICOMMON_LIB}
            ${HIKUP_IDN2_LIB}
            ${HIKUP_UNISTRING_LIB})

    list(APPEND HIKUP_TARGETS hikup-server)
endif()

include(GNUInstallDirs)

install(TARGETS hikup hikup-server
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

# shared data root (created by the install rule below, owned by the
# installing user): the saved-servers list and the system-wide trust store.
# The binaries and the completion script resolve it at runtime, so the same
# value must be baked into both.
set(HIKUP_DATA_DIR "${CMAKE_INSTALL_FULL_DATADIR}/hikup")

target_compile_definitions(hikup PRIVATE HIKUP_DATA_DIR="${HIKUP_DATA_DIR}")
target_compile_definitions(hikup-server PRIVATE HIKUP_DATA_DIR="${HIKUP_DATA_DIR}")

configure_file(hikup-completion.bash hikup-completion.bash @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/hikup-completion.bash
        DESTINATION ${CMAKE_INSTALL_DATADIR}/bash-completion/completions
        RENAME hikup)

install(CODE "
    execute_process(COMMAND id -un OUTPUT_VARIABLE CURRENT_USER OUTPUT_STRIP_TRAILING_WHITESPACE)
    execute_process(COMMAND id -gn OUTPUT_VARIABLE CURRENT_GROUP OUTPUT_STRIP_TRAILING_WHITESPACE)
    file(MAKE_DIRECTORY \"\$ENV{DESTDIR}${HIKUP_DATA_DIR}\")
    file(MAKE_DIRECTORY \"\$ENV{DESTDIR}${HIKUP_DATA_DIR}/trusted-certs\")
    if(NOT EXISTS \"\$ENV{DESTDIR}${HIKUP_DATA_DIR}/servers\")
        file(TOUCH \"\$ENV{DESTDIR}${HIKUP_DATA_DIR}/servers\")
    endif()
    execute_process(COMMAND chown \"\${CURRENT_USER}:\${CURRENT_GROUP}\" \"\$ENV{DESTDIR}${HIKUP_DATA_DIR}\" \"\$ENV{DESTDIR}${HIKUP_DATA_DIR}/servers\" \"\$ENV{DESTDIR}${HIKUP_DATA_DIR}/trusted-certs\"
                    ERROR_QUIET OUTPUT_QUIET)
")
