#include "identity.h"

#include <string>
#include <iomanip>
#include <Windows.h>
#include <objbase.h>

#include <openssl/evp.h>
#include <openssl/sha.h>

namespace Executor::Identity {
    std::string GenerateGUID() {
        GUID guid;
        HRESULT hresult = CoCreateGuid(&guid);

        if (SUCCEEDED(hresult)) {
            char buf[64] = { 0 };
            sprintf_s(buf, sizeof(buf),
                "%08X-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X",
                guid.Data1, guid.Data2, guid.Data3,
                guid.Data4[0], guid.Data4[1], guid.Data4[2], guid.Data4[3],
                guid.Data4[4], guid.Data4[5], guid.Data4[6], guid.Data4[7]);
            return std::string(buf);
        }

        return "";
    }

    std::string GetHardwareID() {

    }
}