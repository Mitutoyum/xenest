#pragma once

#include "client/bridge/listeners/listener.h"

namespace Executor {
    class Bridge;
    class Process;
    class Paths;
    class Logger;
}

namespace Executor::Listeners {
    class WriteFile : public Listener {
    private:
        Bridge& bridge;
        const Process& process;
        const Paths& paths;
        const Logger& logger;

    public:
        WriteFile(Bridge& bridge, const Process& process, const Paths& paths, const Logger& logger);

        std::string GetAction() const override;
        void Callback(const Message& data) override;
    };
}
