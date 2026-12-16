#pragma once

namespace Executor {
    enum EncryptionType {
        ADD,
        SUB,
        RSUB,
        XOR,
        NONE,
    };

    namespace Encryptions {
        namespace ScriptContext {
            inline constexpr EncryptionType VMSTATE_ENC = XOR;
        }

        namespace Udata {
            inline constexpr EncryptionType METATABLE_ENC = RSUB;
        }
    }
}