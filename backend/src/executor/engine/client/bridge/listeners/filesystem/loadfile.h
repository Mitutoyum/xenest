#pragma once

#include "client/bridge/listeners/listener.h"

namespace Executor {
    class Bridge;
    class Paths;
}

namespace Executor::Listeners {
    class LoadFile : public Listener {
    private:
        Bridge& bridge;
        const Paths& paths;

    public:
        LoadFile(Bridge& bridge, const Paths& paths);

        std::string GetAction() const override;
        void Callback(const Message& data) override;
    };
}
