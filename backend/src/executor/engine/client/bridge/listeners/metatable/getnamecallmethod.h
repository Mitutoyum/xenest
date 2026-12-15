#pragma once

#include "client/bridge/listeners/listener.h"

namespace Executor {
    class Bridge;
    class Process;
    class Message;
}

namespace Executor::Listeners {
    class GetNamecallMethod : public Listener {
    private:
        Bridge& bridge;
        const Process& process;

    public:
        GetNamecallMethod(Bridge& bridge, const Process& process);

        std::string GetAction() const override;
        void Callback(const Message& data) override;
    };
}
