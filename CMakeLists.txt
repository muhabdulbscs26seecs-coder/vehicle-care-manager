cmake_minimum_required(VERSION 3.18)
project(VehicleCareManager CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(VCM_BUILD_GUI "Build the Raylib/Raygui GUI application (vcm_gui)" ON)

# Same warning level the project always used; applied to OUR targets only.
function(vcm_enable_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wno-unused-parameter)
    endif()
endfunction()

# ---------------------------------------------------------------
# vcm_core: ALL shared business logic (vehicles, fuel, maintenance, analytics,
# storage, datetime_utils). Nothing in it prints or has a main(), so the console
# and the GUI both link this one library. main.cpp and ui.cpp are console-only.
# ---------------------------------------------------------------
file(GLOB VCM_CORE_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
list(REMOVE_ITEM VCM_CORE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ui.cpp")

add_library(vcm_core STATIC ${VCM_CORE_SOURCES})
target_include_directories(vcm_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
vcm_enable_warnings(vcm_core)
# project_root.cpp is part of vcm_core, so the project folder must be defined HERE.
target_compile_definitions(vcm_core PRIVATE "VCM_PROJECT_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}\"")

# ---------------------------------------------------------------
# vcm_console: the existing console application (executable is still named "vcm").
# ---------------------------------------------------------------
add_executable(vcm_console src/main.cpp src/ui.cpp)
target_link_libraries(vcm_console PRIVATE vcm_core)
set_target_properties(vcm_console PROPERTIES OUTPUT_NAME vcm)
vcm_enable_warnings(vcm_console)
target_compile_definitions(vcm_console PRIVATE "VCM_PROJECT_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}\"")

# ---------------------------------------------------------------
# vcm_gui: the Raylib + Raygui application. Every gui/*.cpp is picked up
# automatically, so adding a file never needs a CMake edit.
# ---------------------------------------------------------------
if(VCM_BUILD_GUI)
    include(cmake/GuiDependencies.cmake)

    file(GLOB VCM_GUI_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/gui/*.cpp")

    add_executable(vcm_gui ${VCM_GUI_SOURCES})
    target_include_directories(vcm_gui PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/gui")
    target_link_libraries(vcm_gui PRIVATE vcm_core vcm_raygui)
    vcm_enable_warnings(vcm_gui)
    target_compile_definitions(vcm_gui PRIVATE "VCM_PROJECT_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}\"")
endif()

# ---------------------------------------------------------------
# The programs read and write the relative folder "data/" (DATA_FOLDER in types.h),
# so they must run from the project root. These make that automatic:
#   cmake --build build --target run_console   (or run_gui)
# and the Visual Studio debugger starts in the project root as well.
# ---------------------------------------------------------------
set_target_properties(vcm_console PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
add_custom_target(run_console COMMAND vcm_console
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" USES_TERMINAL)

if(VCM_BUILD_GUI)
    set_target_properties(vcm_gui PROPERTIES
        VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
    add_custom_target(run_gui COMMAND vcm_gui
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" USES_TERMINAL)
endif()