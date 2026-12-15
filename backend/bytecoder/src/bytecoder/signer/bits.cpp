#include "bytecoder/signer/bits.h"

#include <bit>

namespace Executor {
    bool Bits::Test(int index) const {
        return ( ( index < 64 ? low : high ) >> ( index & 63 ) ) & 1;
    }

    void Bits::Set(int index) {
        ( index < 64 ? low : high ) |= uint64_t( 1 ) << ( index & 63 );
    }

    int Bits::Top() const {
        return high ? 127 - std::countl_zero( high ) : 63 - std::countl_zero( low );
    }

    bool Bits::Empty() const {
        return !( low | high );
    }

    Bits& Bits::operator^=(Bits other) {
        low ^= other.low;
        high ^= other.high;
        return *this;
    }

    Bits operator^(Bits left, Bits right) {
        return left ^= right;
    }
}