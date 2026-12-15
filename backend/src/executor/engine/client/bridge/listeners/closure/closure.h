#pragma once

namespace Executor {
    class Bridge;
    class Process;
    class Container;
    class HookRegistry;
    class Logger;
    class Bytecoder;
}

namespace Executor::Listeners::Closure {
    void Register(Bridge& bridge, const Process& process, const Container& container, Bytecoder& bytecoder, HookRegistry& hook_registry, const Logger& logger);
}