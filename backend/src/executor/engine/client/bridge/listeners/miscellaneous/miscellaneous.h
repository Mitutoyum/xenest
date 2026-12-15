#pragma once

namespace Executor {
    class Bridge;
    class Process;
    class TeleportQueue;
    class Logger;
}

namespace Executor::Listeners::Miscellaneous {
    void Register(Bridge& bridge, const Process& process, TeleportQueue& teleport_queue, const Logger& logger);
}