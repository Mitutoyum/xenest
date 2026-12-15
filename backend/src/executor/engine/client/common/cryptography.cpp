#include "cryptography.h"

#include <string>
#include <sstream>
#include <iomanip>

#include <openssl/evp.h>
#include <openssl/sha.h>

namespace Executor::Cryptography {
    std::string SHA384(const std::string& input) {
        EVP_MD_CTX* context = EVP_MD_CTX_new();
        const EVP_MD* md = EVP_sha384();
        unsigned char hash[EVP_MAX_MD_SIZE];
        unsigned int hash_len;

        EVP_DigestInit_ex(context, md, nullptr);
        EVP_DigestUpdate(context, input.data(), input.length());
        EVP_DigestFinal_ex(context, hash, &hash_len);
        EVP_MD_CTX_free(context);

        std::stringstream ss;
        for (unsigned int i = 0; i < hash_len; i++) {
            ss << std::hex << std::setw(2) << std::setfill('0')
                << static_cast<int>(hash[i]);
        }
        return ss.str();
    }
}