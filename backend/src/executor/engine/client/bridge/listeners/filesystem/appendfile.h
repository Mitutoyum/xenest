#pragma once

#include "client/bridge/listeners/listener.h"

namespace Executor {
    class Bridge;
	class Process;
    class Paths;
}

namespace Executor::Listeners {
    class AppendFile : public Listener {
    private:
        Bridge& bridge;
		const Process& process;
        const Paths& paths;
    public:
        AppendFile(Bridge& bridge, const Process& process, const Paths& paths);

        std::string GetAction() const override;
        void Callback(const Message& data) override;
    };
}
