cmake_minimum_required(VERSION 3.10)
project(VehicleCareManager CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)
file(GLOB SOURCES src/*.cpp)

add_executable(vcm ${SOURCES})

if(MSVC)
    target_compile_options(vcm PRIVATE /W4)
else()
    target_compile_options(vcm PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

# GUI (later, Phase Three): add raylib and a second executable here, e.g.
#   add_executable(vcm_gui gui/main_gui.cpp <all src files except src/main.cpp and src/ui.cpp>)
