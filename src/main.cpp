// main.cpp - program entry. Owner: Muhammad Abdullah.
// Keep this file SHORT: it only connects the modules.

#include <iostream>
#include "types.h"
#include "vehicles.h"
#include "maintenance.h"
#include "storage.h"
#include "ui.h"
#include "project_root.h"

int main() {
    setProjectWorkingDirectory();
    Database db;
    initDatabase(db);

    int skippedLines = 0;
    loadDatabase(db, DATA_FOLDER, skippedLines);
    if (skippedLines > 0) {
        std::cout << skippedLines << " damaged line(s) in the data files were skipped.\n";
    }

    Alert alerts[MAX_ALERTS];
    int alertCount = buildAlerts(db, alerts, MAX_ALERTS);
    showAlerts(db, alerts, alertCount);

    runMainLoop(db);

    saveDatabase(db, DATA_FOLDER);
    freeDatabase(db);
    return 0;
}
