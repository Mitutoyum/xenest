#pragma once

namespace Executor {
    class Bridge;
    class Process;
    class Logger;
}

namespace Executor::Listeners::Metatable {
    void Register(Bridge& bridge, const Process& process, const Logger& logger);
}