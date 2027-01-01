# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      parts.cmake
#       Purpose :   Finds the parts that an emulator's library is made of, for the board and the PC.
#       Date :      1st January 2027
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       LIBDIR is the emulator's source/components. Its parts.cmake, included before this, sets :
#
#           LIBRARY_PARTS           The parts, in the order that their include files are looked for. Each is the emulator's own,
#                                   in LIBDIR, or is in systems or parts here.
#           LIBRARY_DEBUGGER        The CPU debugger's directory, in any of the three (nothing if there isn't one, or more than one)
#           LIBRARY_RUNTIME_<part>  Which of its files (in src) the PC version has, if not all
#           LIBRARY_DEFINITIONS     Definitions for all of it, on both (such as Z80N)
#
#       This makes LIBRARY_PART_INCLUDES, LIBRARY_SOURCES (for the board), LIBRARY_RUNTIME_SOURCES (for the PC, where the runtime has
#       its own for what is the board's hardware), LIBRARY_DEBUGGER_DIR and LIBRARY_DEBUGGER_HEADER.
#
#       A directory in LIBDIR without a src or an include isn't the part : a system can have a debugger for a shared CPU.
#
set(SHARED_DIR ${CMAKE_CURRENT_LIST_DIR}/../systems)
set(PARTS_DIR ${CMAKE_CURRENT_LIST_DIR}/../parts)

#
#       What the PC has of the parts that are the board's hardware. An emulator's parts.cmake can have another of these,
#       if it has such a part too, or more in its own version of one.
#
set(usual_common font.c)
set(usual_display draw.c)
set(usual_usb "")
set(usual_sound beep.c sample.c)
set(usual_storage fileio/changedir.c)
set(usual_network network.c)
foreach(part common display usb sound storage network)
    if (NOT DEFINED LIBRARY_RUNTIME_${part})
        set(LIBRARY_RUNTIME_${part} "${usual_${part}}")
    endif()
endforeach()

set(LIBRARY_PART_INCLUDES "")
set(LIBRARY_SOURCES "")
set(LIBRARY_RUNTIME_SOURCES "")
foreach(part ${LIBRARY_PARTS})
    set(part_dir "")
    foreach(where ${LIBDIR} ${SHARED_DIR} ${PARTS_DIR})
        if (NOT part_dir AND (EXISTS ${where}/${part}/src OR EXISTS ${where}/${part}/include))
            set(part_dir ${where}/${part})
        endif()
    endforeach()
    if (NOT part_dir)
        message(FATAL_ERROR "There is no ${part}, in ${LIBDIR} or in ${CMAKE_CURRENT_LIST_DIR}/..")
    endif()
    list(APPEND LIBRARY_PART_INCLUDES ${part_dir}/include)
    file(GLOB_RECURSE part_sources ${part_dir}/src/*.c ${part_dir}/src/*.cpp ${part_dir}/src/*.[sS])
    list(APPEND LIBRARY_SOURCES ${part_sources})
    if (DEFINED LIBRARY_RUNTIME_${part})                                            # Only some of it is for the PC.
        set(part_sources "")
        foreach(file ${LIBRARY_RUNTIME_${part}})
            list(APPEND part_sources ${part_dir}/src/${file})
        endforeach()
    else()
        list(FILTER part_sources EXCLUDE REGEX "\\.[sS]$")                          # (Those are for the board.)
    endif()
    list(APPEND LIBRARY_RUNTIME_SOURCES ${part_sources})
endforeach()

#
#       Code that is the same in every control.c, menu.c and debugger, which they include.
#
list(APPEND LIBRARY_PART_INCLUDES ${SHARED_DIR}/fragments/include)

set(LIBRARY_DEBUGGER_DIR "")
if (NOT DEFINED LIBRARY_DEBUGGER_HEADER)                                            # (The Plus/4's debugger is a part.)
    set(LIBRARY_DEBUGGER_HEADER "")
endif()
foreach(debugger ${LIBRARY_DEBUGGER})
    set(debugger_dir "")
    foreach(where ${LIBDIR} ${SHARED_DIR} ${PARTS_DIR})
        if (NOT debugger_dir AND EXISTS ${where}/${debugger})
            set(debugger_dir ${where}/${debugger})
        endif()
    endforeach()
    if (NOT debugger_dir)
        message(FATAL_ERROR "There is no ${debugger}")
    endif()
    list(APPEND LIBRARY_DEBUGGER_DIR ${debugger_dir})
    if (NOT LIBRARY_DEBUGGER_HEADER)                                                # (The first one's is the one that -debug starts.)
        file(GLOB LIBRARY_DEBUGGER_HEADER RELATIVE ${debugger_dir} ${debugger_dir}/*_debugger.h)
    endif()
    if (CPU_DEBUGGER)
        file(GLOB debugger_sources ${debugger_dir}/*.c)
        list(APPEND LIBRARY_SOURCES ${debugger_sources})
        list(APPEND LIBRARY_RUNTIME_SOURCES ${debugger_sources})
    endif()
endforeach()
