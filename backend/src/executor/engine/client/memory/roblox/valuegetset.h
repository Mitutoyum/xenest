#pragma once

#include "client/memory/remote_object.h"
#include "client/memory/offsets.h"

namespace Executor::Roblox {
    enum class FastVarType {
        INVALID           = 0x0,
        STATIC            = 0x1,
        DYNAMIC           = 0x2,
        SYNC              = 0x4,
        AB_NEWUSERS       = 0x8,
        AB_NEWSTUDIOUSERS = 0x10,
        AB_ALLUSERS       = 0x20,
        LOCAL_LOCKED      = 0x40,
        ANY               = 0x7F,
    };

    enum class FastVarValueType {
        INVALID = 0x0,
        LOG     = 0x1,
        STRING  = 0x2,
        INT     = 0x3,
        FLAG    = 0x4,
    };

    class ValueGetSet : public RemoteObject {
    public:
        using RemoteObject::RemoteObject;

        FastVarType GetType() const;
        FastVarValueType GetValueType() const;

        template <typename T>
        T Get() const {
            uintptr_t fflag = process->Read<uintptr_t>(address + Offsets::ValueGetSet::Value);
            return process->Read<T>(fflag);
        }

        template <typename T>
        void Set(T value) const {
            uintptr_t fflag = process->Read<uintptr_t>(address + Offsets::ValueGetSet::Value);
            process->Write<T>(fflag, value);
        }
    };
}
