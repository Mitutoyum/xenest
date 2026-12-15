#include "tstring.h"

#include "client/memory/offsets.h"

namespace Executor::Luau {
	int TString::Len() const {
		return ReadFrom<int>(Offsets::TString::Len);
	}

	std::string TString::Data() const {
		int length = Len();

		std::string data;
		data.resize(length);

		if (!process->ReadBuffer(address + Offsets::TString::Data, data.data(), length)) {
			return "";
		}

		return data;
	}
}