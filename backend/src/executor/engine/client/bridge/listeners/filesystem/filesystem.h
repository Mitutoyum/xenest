#pragma once

namespace Executor {
    class Bridge;
    class Process;
    class Paths;
    class Logger;
}

namespace Executor::Listeners::FileSystem {
    void Register(Bridge& bridge, const Process& process, const Paths& paths, const Logger& logger);
}
