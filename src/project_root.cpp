// project_root.cpp - switches to the project folder at start-up.
// CMake defines VCM_PROJECT_DIR (see CMakeLists.txt). Owner: Muhammad Abdullah.
#include <filesystem>
#include <system_error>
#include "project_root.h"

void setProjectWorkingDirectory() {
#ifdef VCM_PROJECT_DIR
    std::error_code error;
    std::filesystem::current_path(VCM_PROJECT_DIR, error);   // if it fails, the program keeps going
#endif
}
