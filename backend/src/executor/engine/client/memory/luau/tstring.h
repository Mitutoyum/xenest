#pragma once

#include "client/memory/remote_object.h"

namespace Executor::Luau {
	class TString : public RemoteObject {
	public:
		using RemoteObject::RemoteObject;

		int Len() const;
		std::string Data() const;
	};
}