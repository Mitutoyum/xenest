#pragma once

namespace Executor {
    class Bridge;
    class Process;
    class Container;
    class Logger;
}

namespace Executor::Listeners::Environment {
    void Register(Bridge& bridge, const Process& process, const Container& container, const Logger& logger);
}