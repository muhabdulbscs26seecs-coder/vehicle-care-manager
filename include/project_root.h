// project_root.h - makes every relative path (data/, gui/assets/) work no matter where
// the program was started from (play button, build folder, terminal).

#ifndef PROJECT_ROOT_H
#define PROJECT_ROOT_H

// Moves the working folder to the project root. Call it first thing in main().
void setProjectWorkingDirectory();

#endif
