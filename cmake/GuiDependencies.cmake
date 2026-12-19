# GuiDependencies.cmake - Raylib and Raygui for the GUI target (vcm_gui).
#
# Both libraries are downloaded by CMake at configure time from fixed release
# tarballs and verified with a SHA256 hash, so every developer builds exactly
# the same sources. Nothing is installed system-wide and no absolute paths are
# used. To upgrade, change the version AND the hash below in one pull request.
#
# Offline machine? Download the two tarballs once, unpack them, and configure with
#   -DFETCHCONTENT_SOURCE_DIR_RAYLIB=<raylib folder>
#   -DFETCHCONTENT_SOURCE_DIR_RAYGUI=<raygui folder>

include(FetchContent)

# Keep the extracted files' timestamps at download time (silences a CMake warning).
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

set(VCM_RAYLIB_VERSION "5.5")
set(VCM_RAYLIB_SHA256  "aea98ecf5bc5c5e0b789a76de0083a21a70457050ea4cc2aec7566935f5e258e")

set(VCM_RAYGUI_VERSION "4.0")
set(VCM_RAYGUI_SHA256  "299c8fcabda68309a60dc858741b76c32d7d0fc533cdc2539a55988cee236812")

# Raylib build options: static library, no examples.
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(BUILD_EXAMPLES    OFF CACHE BOOL "" FORCE)

FetchContent_Declare(raylib
    URL      https://github.com/raysan5/raylib/archive/refs/tags/${VCM_RAYLIB_VERSION}.tar.gz
    URL_HASH SHA256=${VCM_RAYLIB_SHA256}
)

# Raygui is a single header (src/raygui.h). SOURCE_SUBDIR points at a folder that
# does not exist so CMake only downloads it and never runs its own CMakeLists.
FetchContent_Declare(raygui
    URL      https://github.com/raysan5/raygui/archive/refs/tags/${VCM_RAYGUI_VERSION}.tar.gz
    URL_HASH SHA256=${VCM_RAYGUI_SHA256}
    SOURCE_SUBDIR vcm_header_only_no_cmake
)

FetchContent_MakeAvailable(raylib raygui)

# Interface target: "link vcm_raygui" gives raygui.h plus Raylib.
# raygui.h needs RAYGUI_IMPLEMENTATION defined in exactly one .cpp: gui/raygui_impl.cpp.
add_library(vcm_raygui INTERFACE)
target_include_directories(vcm_raygui SYSTEM INTERFACE "${raygui_SOURCE_DIR}/src")
target_link_libraries(vcm_raygui INTERFACE raylib)
