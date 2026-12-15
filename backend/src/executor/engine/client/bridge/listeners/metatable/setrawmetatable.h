#pragma once

#include "client/bridge/listeners/listener.h"

namespace Executor {
    class Bridge;
    class Process;
    class Message;
}

namespace Executor::Listeners {
    class SetRawMetatable : public Listener {
    private:
        Bridge& bridge;
        const Process& process;

    public:
        SetRawMetatable(Bridge& bridge, const Process& process);

        std::string GetAction() const override;
        void Callback(const Message& data) override;
    };
}
