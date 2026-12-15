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
            inline constexpr EncryptionType VMSTATE_ENC = RSUB;
        }

        namespace Udata {
            inline constexpr EncryptionType METATABLE_ENC = XOR;
        }
    }
}