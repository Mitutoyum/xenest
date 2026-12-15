#include "filesystem.h"

#include "client/bridge/bridge.h"
#include "client/process.h"
#include "services/paths.h"

#include "appendfile.h"
#include "delfile.h"
#include "delfolder.h"
// #include "getcustomasset.h"
#include "isfile.h"
#include "isfolder.h"
#include "listfiles.h"
// #include "loadfile.h"
#include "makefolder.h"
#include "readfile.h"
#include "writefile.h"

namespace Executor::Listeners::FileSystem {
    void Register(Bridge& bridge, const Process& process, const Paths& paths, const Logger& logger) {
        bridge.RegisterListener<AppendFile>(bridge, process, paths);
        bridge.RegisterListener<DelFile>(bridge, paths);
        bridge.RegisterListener<DelFolder>(bridge, paths);
        // bridge.RegisterListener<GetCustomAsset>(bridge, paths);
        bridge.RegisterListener<IsFile>(bridge, paths);
        bridge.RegisterListener<IsFolder>(bridge, paths);
        bridge.RegisterListener<ListFiles>(bridge, paths);
        // bridge.RegisterListener<LoadFile>(bridge, paths);
        bridge.RegisterListener<MakeFolder>(bridge, paths);
        bridge.RegisterListener<ReadFile>(bridge, paths);
        bridge.RegisterListener<WriteFile>(bridge, process, paths, logger);
    }
}
