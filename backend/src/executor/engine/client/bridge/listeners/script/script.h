#pragma once

namespace Executor {
    class Bridge;
    class Process;
    class Bytecoder;
    class Logger;
}

namespace Executor::Listeners::Script {
    void Register(Bridge& bridge, const Process& process, Bytecoder& bytecoder, const Logger& logger);
}