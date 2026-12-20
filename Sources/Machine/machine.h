#pragma once

#include <string>

#define BAMBU_MACHINE_PATH "BAMBU_HOME"
#define BAMBU_MACHINE_NAME "Bambu Machine"
#define BAMBU_MACHINE_DATA "Registry"
#define BAMBU_MACHINE_CODE "com.bambu.machine"

#define BAMBU_MACHINE_ROM "bin"
#define BAMBU_MACHINE_FNT "fnt"
#define BAMBU_MACHINE_DB "db"

#ifdef _WIN32
#define BAMBU_MACHINE_DLL "dll"
#else
#define BAMBU_MACHINE_DLL "so"
#endif

namespace Bambu
{
    bool MachineStartup(const std::string& module_name);

    void MachineShutdown();

    bool MachineExecute(const std::string& filename);

    void MachineInterrupt(int code);
}
