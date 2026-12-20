cmake_minimum_required(VERSION 3.25)

if(NOT APPLE AND NOT DEFINED CMAKE_C_COMPILER AND NOT DEFINED ENV{CC})
    find_program(INDUCT_CLANG clang)
    if(INDUCT_CLANG)
        set(CMAKE_C_COMPILER "${INDUCT_CLANG}" CACHE FILEPATH "C compiler")
    endif()
endif()

project(induct VERSION 4.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

find_package(Git QUIET)
if(GIT_FOUND)
    execute_process(
        COMMAND "${GIT_EXECUTABLE}" rev-parse --short HEAD
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        OUTPUT_VARIABLE INDUCT_GIT_HASH
        ERROR_QUIET
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
endif()
if(NOT INDUCT_GIT_HASH)
    set(INDUCT_GIT_HASH "unknown")
endif()

include(CheckIPOSupported)
check_ipo_supported(RESULT INDUCT_IPO_SUPPORTED OUTPUT INDUCT_IPO_ERROR)
if(INDUCT_IPO_SUPPORTED)
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)
endif()

set(INDUCT_SOURCES
    src/renderers/software.c
    src/decoders/png.c
    src/cache.c
    src/format.c
    src/keys.c
    src/main.c
    src/paint.c
    src/painters.c
    src/window.c
    src/renderer.c
    src/test.c
    src/widget.c
    src/view.c
)

option(INDUCT_USE_SANITIZERS "Enable address and undefined behavior sanitizers" OFF)
option(INDUCT_BUILD_TESTS "Compile the induct test suite into the module" OFF)

add_library(induct SHARED ${INDUCT_SOURCES})

set_target_properties(induct PROPERTIES
    OUTPUT_NAME "induct.rdt"
    PREFIX ""
)

target_compile_definitions(induct PRIVATE INDUCT_BUILD_LIB)
if(WIN32)
    target_compile_definitions(induct PUBLIC INDUCT_USE_LIB)
endif()

if(UNIX AND NOT APPLE)
    find_package(X11 REQUIRED)
    target_include_directories(induct PRIVATE ${X11_INCLUDE_DIR})
    target_link_libraries(induct PRIVATE ${X11_LIBRARIES})

    if(X11_Xrender_FOUND)
        target_include_directories(induct PRIVATE ${X11_Xrender_INCLUDE_PATH})
        target_link_libraries(induct PRIVATE ${X11_Xrender_LIB})
        target_compile_definitions(induct PRIVATE INDUCT_HAVE_XRENDER=1)
    endif()
endif()

find_package(Freetype REQUIRED)
target_link_libraries(induct PRIVATE Freetype::Freetype)

find_package(PNG REQUIRED)
target_link_libraries(induct PRIVATE PNG::PNG)

target_include_directories(induct PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

if(NOT WIN32)
    target_link_libraries(induct PRIVATE m)
endif()

if(INDUCT_USE_SANITIZERS AND NOT WIN32)
    target_compile_options(induct PRIVATE
        -fsanitize=address,undefined
        -fno-omit-frame-pointer
    )
    target_link_options(induct PRIVATE
        -fsanitize=address,undefined
    )
endif()

if(INDUCT_BUILD_TESTS)
    target_compile_definitions(induct PRIVATE
        INDUCT_TESTING
        INDUCT_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
    )
endif()

if(NOT WIN32)
    set(INDUCT_WARNING_FLAGS
        -Wall
        -Wextra
        -Werror
        -Wno-uninitialized
        -Wno-unused
        -Wno-unused-parameter
    )
    if(CMAKE_C_COMPILER_ID MATCHES "Clang")
        list(APPEND INDUCT_WARNING_FLAGS
            -Wno-initializer-overrides
            -Wno-unused-command-line-argument
        )
    endif()
    target_compile_options(induct PRIVATE ${INDUCT_WARNING_FLAGS})
endif()

install(TARGETS induct
    EXPORT InductTargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(DIRECTORY include/induct/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/induct)

install(EXPORT InductTargets
    FILE InductTargets.cmake
    NAMESPACE Induct::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Induct
)

set(Induct_VERSION ${PROJECT_VERSION})
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/InductConfigVersion.cmake"
    VERSION ${Induct_VERSION}
    COMPATIBILITY SameMajorVersion
)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/InductConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/InductConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Induct
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/InductConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/InductConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Induct
)

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/induct.pc.in"
    "${CMAKE_CURRENT_BINARY_DIR}/induct.pc"
    @ONLY
)

install(FILES "${CMAKE_CURRENT_BINARY_DIR}/induct.pc"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig
)

set(CPACK_PACKAGE_NAME "induct")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "A declarative GUI library for Reduct")
set(CPACK_PACKAGE_VENDOR "Kai Norberg")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/KaiNorberg/Induct")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
set(CPACK_RESOURCE_FILE_README "${CMAKE_CURRENT_SOURCE_DIR}/README.md")
set(CPACK_PACKAGE_FILE_NAME "${CPACK_PACKAGE_NAME}-${CPACK_PACKAGE_VERSION}-${CMAKE_SYSTEM_PROCESSOR}")
set(CPACK_SOURCE_GENERATOR "TGZ")
set(CPACK_SOURCE_PACKAGE_FILE_NAME "${CPACK_PACKAGE_NAME}-${CPACK_PACKAGE_VERSION}-source")
set(CPACK_SOURCE_IGNORE_FILES
    "/build/"
    "/build-debug/"
    "/build-testing/"
    "/build-fuzzing/"
    "/.git/"
    "/.vscode/"
    "/.zed/"
    "/.cache/"
    "/temp/"
    "/meta/docs/"
    "\\\\.bak$"
    "\\\\.zst$"
)

set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Kai Norberg")
set(CPACK_DEBIAN_PACKAGE_SECTION "devel")
set(CPACK_DEBIAN_PACKAGE_DEPENDS "libc6 (>= 2.17)")

set(CPACK_RPM_PACKAGE_GROUP "Development/Libraries")
set(CPACK_RPM_PACKAGE_LICENSE "MIT")
set(CPACK_RPM_PACKAGE_URL "https://github.com/KaiNorberg/Induct")

include(CPack)
