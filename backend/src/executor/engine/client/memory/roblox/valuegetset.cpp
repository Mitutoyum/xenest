#include "valuegetset.h"

namespace Executor::Roblox {
    FastVarType ValueGetSet::GetType() const {
        return ReadFrom<FastVarType>(Offsets::ValueGetSet::FastVarType);
    }

    FastVarValueType ValueGetSet::GetValueType() const {
        return ReadFrom<FastVarValueType>(Offsets::ValueGetSet::FastVarValueType);
    }
}