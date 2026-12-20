#include "machine.h"

#include "Sources/Utility/arg_iterator.h"
#include "Sources/Utility/filesystem.h"

int main(int argc, char* argv[])
{
    auto arg_iterator = Bambu::ArgumentIterator(argv, argc, 0);
    auto executable_file = Bambu::ArgumentIteratorNext(arg_iterator);
    auto firmware_file = Bambu::ArgumentIteratorNext(arg_iterator);
    auto terminal_id = Bambu::GetFileStem(executable_file);

    if (!Bambu::MachineStartup(terminal_id.string())) {
        Bambu::MachineShutdown();
        return 1;
    }

    auto firmware_local = Bambu::ReplaceExtension(executable_file, BAMBU_MACHINE_ROM);
    auto firmware_path = firmware_file ? firmware_file : firmware_local;
    auto firmware_result = Bambu::MachineExecute(firmware_path.string());

    Bambu::MachineShutdown();

    return firmware_result == false;
}
