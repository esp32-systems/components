# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      runtime.cmake
#       Purpose :   The PC version of an emulator : an application, with its library, using SDL 3.
#       Date :      1st January 2027
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       An emulator's source/runtime/CMakeLists.txt sets WINDOW_TITLE, and includes this. ROOTDIR is its
#       source directory, and APPDIR the application's.
#
#       The runtime replaces the parts that are the board's hardware (common, display, usb, sound output,
#       storage and network) with its own, in source/, and uses the rest as they are. A file with the same
#       name in the emulator's own source/runtime/source is used instead of the one here, and others there
#       are added. The parts are in the emulator's components/parts.cmake, for both versions.
#
if (NOT CMAKE_BUILD_TYPE)                                                           # Optimised, unless asked otherwise
    set(CMAKE_BUILD_TYPE Release)                                                   # (-DCMAKE_BUILD_TYPE=Debug).
endif()

set(LIBDIR ${ROOTDIR}/components)
include(${LIBDIR}/parts.cmake)
include(${ROOTDIR}/shared/environment/parts.cmake)

add_compile_definitions(RUNTIME)
add_compile_definitions(DEBUG)
if ("sound" IN_LIST LIBRARY_PARTS)
    add_compile_definitions(RUNTIME_SOUND)
endif()
foreach(definition ${LIBRARY_DEFINITIONS})
    add_compile_definitions(${definition})
endforeach()
#
#       Paths : -DBACKSLASH=0 or 1, otherwise by system.
#
if (NOT DEFINED BACKSLASH)
    if (WIN32)
        set(BACKSLASH 1)
    else()
        set(BACKSLASH 0)
    endif()
endif()
add_compile_definitions(BACKSLASH=${BACKSLASH})
#
#       The CPU debugger, as on the board, only if the application asks for it
#       (CPU_DEBUGGER = 1 in its Makefile). -debug starts it stopped.
#
option(CPU_DEBUGGER "Include the CPU debugger" OFF)
if (CPU_DEBUGGER)
    add_compile_definitions(CPU_DEBUGGER)
endif()

if (NOT DEFINED RUNTIME_WARNINGS)
    set(RUNTIME_WARNINGS -Wall -Wno-unused-variable -Wno-unused-function -Werror -Wno-char-subscripts)
endif()
add_compile_options(${RUNTIME_WARNINGS})
#
#       Include files : its own runtime's, this one's, the library's, and its parts', in their order.
#
include_directories(include ${CMAKE_CURRENT_LIST_DIR}/include ${LIBDIR}/include ${LIBRARY_PART_INCLUDES})
if (LIBRARY_DEBUGGER_DIR)
    include_directories(${LIBRARY_DEBUGGER_DIR})
endif()
find_package(SDL3 REQUIRED CONFIG COMPONENTS SDL3)
#
#       The runtime. The command line is there too : an application has a start.h if it starts files in its own way.
#
file(GLOB_RECURSE own_sources RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}/source "source/*.c")
file(GLOB_RECURSE shared_sources RELATIVE ${CMAKE_CURRENT_LIST_DIR}/source "${CMAKE_CURRENT_LIST_DIR}/source/*.c")
if (NOT "sound" IN_LIST LIBRARY_PARTS)
    list(FILTER shared_sources EXCLUDE REGEX "^sound/")
endif()
if (NOT "network" IN_LIST LIBRARY_PARTS)
    list(FILTER shared_sources EXCLUDE REGEX "^network/")
endif()
set(RUNTIME_SOURCES "")
foreach(file ${own_sources})
    list(APPEND RUNTIME_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/source/${file})
endforeach()
foreach(file ${shared_sources})
    if (NOT ${file} IN_LIST own_sources)
        list(APPEND RUNTIME_SOURCES ${CMAKE_CURRENT_LIST_DIR}/source/${file})
    endif()
endforeach()
set_property(SOURCE ${RUNTIME_SOURCES} APPEND PROPERTY COMPILE_DEFINITIONS "WINDOW_TITLE=\"${WINDOW_TITLE}\"")
if (LIBRARY_DEBUGGER_HEADER)
    set_property(SOURCE ${RUNTIME_SOURCES} APPEND PROPERTY COMPILE_DEFINITIONS "DEBUGGER_HEADER=\"${LIBRARY_DEBUGGER_HEADER}\"")
endif()
set(ARGUMENTS_SOURCE ${ROOTDIR}/shared/systems/common/runtime/arguments.c)
if (NOT RUNTIME_OWN_ARGUMENTS)                                                      # (The loader has nothing to start.)
    list(APPEND RUNTIME_SOURCES ${ARGUMENTS_SOURCE})
endif()
if (EXISTS ${APPDIR}/start.h)
    set_source_files_properties(${ARGUMENTS_SOURCE} PROPERTIES COMPILE_DEFINITIONS "START_FILE=\"${APPDIR}/start.h\"")
endif()
#
#       The application. One that needs more than its own directory (as its CMakeLists.txt does on the board) has
#       a runtime.cmake, which adds them to APP_SOURCES and include_directories. LIBDIR is the library.
#
file(GLOB APP_TOP_SOURCES "${APPDIR}/*.[csS]")
file(GLOB_RECURSE APP_SOURCES "${APPDIR}/app/*.[csS]")
include_directories(${APPDIR}/include)
if (EXISTS ${APPDIR}/runtime.cmake)
    include(${APPDIR}/runtime.cmake)
endif()
#
#       --help : the runtime's options, then the application's, from help.txt in its directory
#       (if it has one), made into apphelp.h. Changing help.txt runs CMake again.
#
get_filename_component(APP_NAME ${APPDIR} NAME)
set(APP_HELP "")
if (EXISTS ${APPDIR}/help.txt)
    file(READ ${APPDIR}/help.txt APP_HELP)
    string(REPLACE "\\" "\\\\" APP_HELP "${APP_HELP}")
    string(REPLACE "\"" "\\\"" APP_HELP "${APP_HELP}")
    string(REPLACE "\n" "\\n\"\n    \"" APP_HELP "${APP_HELP}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${APPDIR}/help.txt)
endif()
file(WRITE ${CMAKE_BINARY_DIR}/apphelp.h.new "static const char APP_NAME[] = \"${APP_NAME}\";\nstatic const char APP_HELP[] =\n    \"${APP_HELP}\";\n")
configure_file(${CMAKE_BINARY_DIR}/apphelp.h.new ${CMAKE_BINARY_DIR}/generated/apphelp.h COPYONLY)
include_directories(${CMAKE_BINARY_DIR}/generated)
#
#       The library's parts are a static library, as they are on the board : an application
#       gets only the parts it uses (the tests have no machine).
#
add_library(shared STATIC ${LIBRARY_RUNTIME_SOURCES})
#
#       commit.h (BUILD_COMMIT, the git commit), written at every build : see commit.cmake.
#
set(COMMIT_HEADER ${CMAKE_BINARY_DIR}/generated/commit.h)
set(COMMIT_COMMAND ${CMAKE_COMMAND} -DSOURCE=${ROOTDIR}/.. -DOUTPUT=${COMMIT_HEADER}
                   -P ${ROOTDIR}/shared/environment/commit.cmake)
execute_process(COMMAND ${COMMIT_COMMAND})
add_custom_target(build_commit ALL COMMAND ${COMMIT_COMMAND} BYPRODUCTS ${COMMIT_HEADER})
add_dependencies(shared build_commit)
target_link_libraries(shared PRIVATE SDL3::SDL3 m)
add_executable(runtime ${APP_TOP_SOURCES} ${APP_SOURCES} ${RUNTIME_SOURCES})
target_link_libraries(runtime PRIVATE shared SDL3::SDL3 m)
#
#       http:// and https:// need libcurl. Without it the rest still works.
#
if ("network" IN_LIST LIBRARY_PARTS)
    find_package(CURL)
    if (CURL_FOUND)
        target_compile_definitions(runtime PRIVATE HAVE_CURL)
        target_link_libraries(runtime PRIVATE CURL::libcurl)
    else()
        message(STATUS "libcurl isn't here, so http:// and https:// won't work")
    endif()
endif()
if (WIN32)
    target_link_libraries(runtime PRIVATE ws2_32 winhttp)                           # -control's TCP port, and http
endif()
