#include "proto.h"
#include "tvalue.h"
#include "tstring.h"

#include "client/memory/offsets.h"


namespace Executor::Luau {
	TValue Proto::K() const {
		return TValue(ReadFrom<uintptr_t>(Offsets::Proto::K), process);
	}

	uintptr_t Proto::P() const {
		return ReadFrom<uintptr_t>(Offsets::Proto::P);
	}

	uintptr_t Proto::Code() const {
		return ReadFrom<uintptr_t>(Offsets::Proto::Code);
	}

	std::string Proto::DebugName() const {
		return TString(ReadFrom<uintptr_t>(Offsets::Proto::DebugName), process).Data();
	}

	int Proto::SizeK() const {
		return ReadFrom<int>(Offsets::Proto::SizeK);
	}

	int Proto::SizeP() const {
		return ReadFrom<int>(Offsets::Proto::SizeP);
	}

	int Proto::SizeCode() const {
		return ReadFrom<int>(Offsets::Proto::SizeCode);
	}

	uint8_t Proto::MaxStackSize() const {
		return ReadFrom<uint8_t>(Offsets::Proto::MaxStackSize);
	}

	uint8_t Proto::IsVarArg() const {
		return ReadFrom<uint8_t>(Offsets::Proto::IsVarArg);
	}

	uint8_t Proto::NumParams() const {
		return ReadFrom<uint8_t>(Offsets::Proto::NumParams);
	}

}