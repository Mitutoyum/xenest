#pragma once

#include "client/bridge/listeners/listener.h"

namespace Executor {
    class Bridge;
    class Process;
    class Message;
}

namespace Executor::Listeners {
    class IsReadOnly : public Listener {
    private:
        Bridge& bridge;
        const Process& process;

    public:
        IsReadOnly(Bridge& bridge, const Process& process);

        std::string GetAction() const override;
        void Callback(const Message& data) override;
    };
}
