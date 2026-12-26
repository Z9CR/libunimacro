cmake_minimum_required(VERSION 3.16)
project(umacro VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(umacro src/umacro.c)
add_library(umacro::umacro ALIAS umacro)
set_target_properties(umacro PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
target_include_directories(umacro
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
)
if(NOT MSVC)
    target_compile_options(umacro PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(WIN32)
    target_sources(umacro PRIVATE src/platform_windows.c)
elseif(APPLE)
    target_sources(umacro PRIVATE src/platform_macos.c)
    target_link_libraries(umacro PRIVATE
        "-framework CoreFoundation"
        "-framework CoreGraphics"
        "-framework ApplicationServices"
    )
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_sources(umacro PRIVATE src/platform_linux.c)
    find_package(X11 QUIET)
    if(X11_FOUND AND TARGET X11::Xtst)
        target_sources(umacro PRIVATE src/platform_x11.c)
        target_compile_definitions(umacro PRIVATE UMACRO_HAVE_X11=1)
        target_link_libraries(umacro PRIVATE X11::X11 X11::Xtst)
    endif()
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(LIBEI QUIET libei-1.0)
        pkg_check_modules(LIBOEFFIS QUIET liboeffis-1.0)
    endif()
    if(LIBEI_FOUND AND LIBOEFFIS_FOUND)
        target_sources(umacro PRIVATE src/platform_wayland_ei.c)
        target_compile_definitions(umacro PRIVATE UMACRO_HAVE_LIBEI=1)
        target_include_directories(umacro PRIVATE ${LIBEI_INCLUDE_DIRS} ${LIBOEFFIS_INCLUDE_DIRS})
        target_link_libraries(umacro PRIVATE ${LIBEI_LIBRARIES} ${LIBOEFFIS_LIBRARIES})
    endif()
elseif(CMAKE_SYSTEM_NAME STREQUAL "FreeBSD")
    target_sources(umacro PRIVATE src/platform_freebsd.c)
    find_package(X11 QUIET)
    if(X11_FOUND AND TARGET X11::Xtst)
        target_sources(umacro PRIVATE src/platform_x11.c)
        target_compile_definitions(umacro PRIVATE UMACRO_HAVE_X11=1)
        target_link_libraries(umacro PRIVATE X11::X11 X11::Xtst)
    endif()
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(LIBEI QUIET libei-1.0)
        pkg_check_modules(LIBOEFFIS QUIET liboeffis-1.0)
    endif()
    if(LIBEI_FOUND AND LIBOEFFIS_FOUND)
        target_sources(umacro PRIVATE src/platform_wayland_ei.c)
        target_compile_definitions(umacro PRIVATE UMACRO_HAVE_LIBEI=1)
        target_include_directories(umacro PRIVATE ${LIBEI_INCLUDE_DIRS} ${LIBOEFFIS_INCLUDE_DIRS})
        target_link_libraries(umacro PRIVATE ${LIBEI_LIBRARIES} ${LIBOEFFIS_LIBRARIES})
    endif()
else()
    message(FATAL_ERROR "Unsupported operating system: ${CMAKE_SYSTEM_NAME}")
endif()
if(UNIX AND NOT APPLE)
    target_link_libraries(umacro PRIVATE m)
endif()

include(GNUInstallDirs)
install(TARGETS umacro
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(DIRECTORY include/umacro DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES single_include/umacro.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

include(CTest)
if(BUILD_TESTING)
    add_executable(umacro_api_test
        tests/fake_platform.c
        tests/test_api.c
        src/umacro.c
    )
    target_include_directories(umacro_api_test PRIVATE include src tests)
    if(NOT MSVC)
        target_compile_options(umacro_api_test PRIVATE
            -Wall -Wextra -Wpedantic
        )
    endif()
    if(UNIX AND NOT APPLE)
        target_link_libraries(umacro_api_test PRIVATE m)
    endif()
    add_test(NAME umacro_api_test COMMAND umacro_api_test)

    add_executable(umacro_single_header_compile
        tests/single_header_compile.c
    )
    target_include_directories(umacro_single_header_compile PRIVATE
        single_include
    )
    if(APPLE)
        target_link_libraries(umacro_single_header_compile PRIVATE
            "-framework CoreFoundation"
            "-framework CoreGraphics"
            "-framework ApplicationServices"
        )
    elseif(UNIX)
        target_link_libraries(umacro_single_header_compile PRIVATE m)
    endif()
    if(CMAKE_SYSTEM_NAME STREQUAL "FreeBSD")
        if(X11_FOUND AND TARGET X11::Xtst)
            target_link_libraries(umacro_single_header_compile PRIVATE
                X11::X11 X11::Xtst
            )
        endif()
    endif()
    add_test(NAME umacro_single_header_compile
        COMMAND umacro_single_header_compile
    )

    if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND X11_FOUND AND
       TARGET X11::Xtst)
        add_executable(umacro_single_header_x11_compile
            tests/single_header_compile.c
        )
        target_include_directories(umacro_single_header_x11_compile PRIVATE
            single_include
        )
        target_compile_definitions(umacro_single_header_x11_compile PRIVATE
            UMACRO_USE_X11=1
        )
        target_link_libraries(umacro_single_header_x11_compile PRIVATE
            X11::X11 X11::Xtst m
        )
        add_test(NAME umacro_single_header_x11_compile
            COMMAND umacro_single_header_x11_compile
        )
    endif()
endif()

option(UMACRO_BUILD_EXAMPLES "Build libunimacro examples" OFF)
if(UMACRO_BUILD_EXAMPLES)
    add_executable(umacro_example example/basic.c)
    target_link_libraries(umacro_example PRIVATE umacro::umacro)
endif()
