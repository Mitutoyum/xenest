#include "bytecoder/signer/basis.h"

#include <bit>

namespace Executor {
    void Basis::Insert(Bits value) {
        while ( !value.Empty( ) ) {
            const int pivot = value.Top( );

            if (rows[pivot].Empty( )) {
                rows[pivot] = value;
                ++count;
                return;
            }

            value ^= rows[ pivot ];
        }
    }

    Bits Basis::Reduce(Bits value) const {
        for ( int pivot = 127; pivot >= 0; --pivot ) {
            if (value.Test(pivot))
                value ^= rows[pivot];
        }

        return value;
    }

    std::vector<Bits> Basis::Kernel() const {
        std::vector<Bits> result;
        for (int free = 0; free < 128; ++free) {
            if (!rows[free].Empty())
                continue;

            Bits value;
            value.Set(free);

            for (int pivot = 0; pivot < 128; ++pivot) {
                const Bits& row = rows[ pivot ];
                if ( ( std::popcount( row.low & value.low ) + std::popcount( row.high & value.high ) ) & 1 )
                    value.Set(pivot);
            }

            result.push_back(value);
        }

        return result;
    }
}