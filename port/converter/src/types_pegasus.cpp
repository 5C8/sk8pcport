// Registration of the pegasus lane (object types 0xEB00xx and EA::ArenaDictionary 0xEC0010).
// The descriptions are in src/types_pegasus_*.cpp, one register function per file.
#include "sk8conv/typedesc.h"

namespace sk8 {

void register_types_pegasus_core();
void register_types_pegasus_render();
void register_types_pegasus_world();
void register_types_pegasus_ai();

void register_types_pegasus() {
    register_types_pegasus_core();
    register_types_pegasus_render();
    register_types_pegasus_world();
    register_types_pegasus_ai();
}

} // namespace sk8
