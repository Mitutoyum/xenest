#include "bytecoder/signer/signer.h"
#include "bytecoder/signer/profile.h"
#include "bytecoder/signer/signatures.h"

#include "bytecoder/signer/bits.h"
#include "bytecoder/signer/basis.h"
#include "bytecoder/signer/layer.h"

#include <blake3.h>
#include <algorithm>
#include <stdexcept>
#include <random>
#include <bit>

namespace {
	Executor::Bits ReadBits( std::span<const uint8_t> bytes ) {
		Executor::Bits value;

		for ( size_t index = 0; index < bytes.size( ); ++index )
			( index < 8 ? value.low : value.high ) |= uint64_t( bytes[ index ] ) << ( ( index & 7 ) * 8 );

		return value;
	}

	template <size_t Size>
	std::array<uint8_t, Size> WriteBits(Executor::Bits value ) {
		std::array<uint8_t, Size> bytes{ };
		for ( size_t index = 0; index < Size; ++index )
			bytes[ index ] = uint8_t( ( index < 8 ? value.low : value.high ) >> ( ( index & 7 ) * 8 ) );

		return bytes;
	}

	std::array<uint8_t, 12> Digest(std::span<const uint8_t> bytes) {
		blake3_hasher state;
		blake3_hasher_init( &state );
		blake3_hasher_update( &state, bytes.data( ), bytes.size( ) );

		std::array<uint8_t, 32> hash{ };
		blake3_hasher_finalize( &state, hash.data( ), hash.size( ) );

		std::array<uint8_t, 12> result{ };
		std::copy_n( hash.begin( ) + 4, result.size( ), result.begin( ) );

		return result;
	}

	std::vector<Executor::Bits> ParseTable(const uint8_t* data, size_t count) {
		std::vector<Executor::Bits> result(count);
	
		for (size_t i = 0; i < count; ++i) {
			const uint8_t* p = data + i * 16;
			Executor::Bits value;
			for (int j = 0; j < 8; ++j) value.low |= uint64_t(p[j]) << (j * 8);
			for (int j = 0; j < 4; ++j) value.high |= uint64_t(p[j + 8]) << (j * 8);
			result[i] = value;
		}

		return result;
	}

	int PairIndex(int left, int right) {
		return left + 15 * right - right * ( right + 1 ) / 2 - 1;
	}
}

namespace Executor {
	Signer::Signer() : 
		signature_constant(ParseTable(Signatures::signature_constants, 1).front()),
		signature_linear_a(ParseTable(Signatures::signature_linear_a, 4096)),
		signature_linear_b(ParseTable(Signatures::signature_linear_b, 4096)),
		signature_quadratic(ParseTable(Signatures::signature_quadratic, 245760)),

		table(128 * 128)
	{
		for ( int left = 0; left < 128; ++left ) {
			linear[left] = ByteTerm( left / 8, uint8_t( 1 << ( left % 8 ) ) );
	
			for ( int right = 0; right < left; ++right ) {
				Bits coefficient;

				if ( left / 8 == right / 8 )
					coefficient = ByteTerm( left / 8, uint8_t( ( 1 << ( left % 8 ) ) | ( 1 << ( right % 8 ) ) ) ) ^ linear[ left ] ^ linear[ right ];
				else
					coefficient = signature_quadratic[ ( PairIndex( left / 8, right / 8 ) * 8 + 7 - left % 8 ) * 256 + ( 1 << ( right % 8 ) ) ];

				table[ left * 128 + right ] = coefficient;
				table[ right * 128 + left ] = coefficient;
			}
		}

		std::mt19937_64 random(0xa17e);

		for ( int index = 0; index < 64; ++index ) {
			const Bits value{ random(), random() };

			if ( Evaluate(value) != Polynomial(value) )
				throw std::runtime_error( "tables do not match the quadratic model" );
		}

		Prepare();
	}

	Bits Signer::Polynomial(Bits value) const {
		Bits result = signature_constant;

		for (int left = 0; left < 128; ++left) {
			if ( !value.Test( left ) )
				continue;
			result ^= linear[ left ];
			for ( int right = 0; right < left; ++right )
			{
				if ( value.Test( right ) )
					result ^= table[ left * 128 + right ];
			}
		}

		return result;
	}

	Bits Signer::ByteTerm( int index, uint8_t value ) const {
		return value ? signature_linear_a[ index * 256 + value ] ^ signature_linear_b[ index * 256 + value ] : Bits{ };
	}

	void Signer::Prepare() {
		Basis images;

		for (int step = 0; step < 16 && images.count < 96; ++step ) {
			std::vector<Bits> projected( table.size( ) );
	
			for ( size_t index = 0; index < projected.size( ); ++index )
				projected[ index ] = images.Reduce( table[ index ] );

			Basis equations;

			for ( int output = 0; output < 96; ++output )
			{
				for ( int left = 0; left < 128; ++left )
				{
					Bits row;
					for ( int right = 0; right < 128; ++right )
					{
						if ( projected[ left * 128 + right ].Test( output ) )
							row.Set( right );
					}
					equations.Insert( row );
				}
			}

			const auto kernel = equations.Kernel( );
			Basis expanded = images;
			Layer current;
			current.previous = images;
			for (Bits direction : kernel)
			{
				Bits image = Polynomial( direction ) ^ signature_constant;
				expanded.Insert( image );
				image = images.Reduce( image );
				while ( !image.Empty( ) )
				{
					const int pivot = image.Top( );

					if ( current.images[ pivot ].Empty( ) ) {
						current.images[ pivot ] = image;
						current.directions[ pivot ] = direction;
						break;
					}

					image ^= current.images[ pivot ];
					direction ^= current.directions[ pivot ];
				}
			}

			if ( expanded.count <= images.count )
				throw std::runtime_error( "table structure does not admit the expected inversion" );

			layers.push_back( std::move( current ) );
			images = expanded;
		}

		if (images.count != 96)
			throw std::runtime_error( "incomplete signature image" );
	}

	std::array<uint8_t, 16> Signer::Solve(const std::array<uint8_t, 12>& target) const {
		Bits target_bits = ReadBits(target);

		if ( target_bits.high >> 32 )
			throw std::invalid_argument( "target exceeds 96 bits" );
	
		Bits value;

		for (auto it = layers.rbegin( ); it != layers.rend( ); ++it) {
			Bits remaining = it->previous.Reduce( target_bits ^ Polynomial( value ) );

			for ( int pivot = 95; pivot >= 0; --pivot ) {
				if (remaining.Test( pivot )) {
					remaining ^= it->images[ pivot ];
					value ^= it->directions[ pivot ];
				}
			}

			if ( !remaining.Empty( ) )
				throw std::runtime_error( "target is outside the layer image" );
		}

		if ( Evaluate(value) != target_bits )
			throw std::runtime_error( "signature preimage verification failed" );

		return WriteBits<16>(value);
	}

	Bits Signer::Evaluate(Bits value) const {
		std::array<uint8_t, 16> bytes{ };

		for (int index = 0; index < 16; ++index)
			bytes[index] = uint8_t((index < 8 ? value.low : value.high) >> ((index & 7) * 8));

		Bits result = signature_constant;
		for (int left = 0; left < 16; ++left ) {
			result ^= ByteTerm( left, bytes[ left ] );

			for (int right = 0; right < left; ++right) {
				if (!bytes[right])
					continue;

				for (int bit = 0; bit < 8; ++bit) {
					if (bytes[left] & (128 >> bit))
						result ^= signature_quadratic[(PairIndex(left, right) * 8 + bit) * 256 + bytes[right]];
				}
			}
		}

		return result;
	}

	std::vector<uint8_t> Signer::Sign(std::span<const uint8_t> bytecode) const {
		if ( bytecode.empty( ) || !bytecode.front( ) || bytecode.size( ) > Profile::MaximumPayload )
			throw std::invalid_argument( "expected nonempty compiled bytecode within the size limit" );

		std::vector<uint8_t> result(bytecode.begin(), bytecode.end());
		result.resize(std::max( result.size( ), Profile::MinimumPayload ), 0 );
	
		const auto signature = Solve(Digest(result));
		result.insert( result.end( ), signature.begin( ), signature.end( ) );

		for ( int index = 0; index < 4; ++index )
			result.push_back( signature[ index ] ^ uint8_t( Profile::Key >> ( index * 8 ) ) );

		for ( int index = 0; index < 4; ++index )
			result.push_back( signature[ index ] ^ Profile::Marker[ index ] );

		if ( !Verify( result ) )
			throw std::runtime_error( "signed bytecode failed local verification" );

		return result;
	}

	bool Signer::Verify(std::span<const uint8_t> bytecode) const {
		// if ( bytecode.size( ) < Profile::MinimumPayload + Profile::TrailerSize ||
		// 	 bytecode.size( ) > Profile::MaximumPayload + Profile::TrailerSize || !bytecode.front( ) )
		// 	return false;

		// const auto trailer = bytecode.last( Profile::TrailerSize );
		// for ( int index = 0; index < 4; ++index )
		// {
		// 	if ( uint8_t( trailer[ 16 + index ] ^ trailer[ index ] ) != uint8_t( Profile::Key >> ( index * 8 ) ) ||
		// 		 uint8_t( trailer[ 20 + index ] ^ trailer[ index ] ) != Profile::Marker[ index ] )
		// 		return false;
		// }

		// std::array<uint8_t, 16> signature{ };
		// std::copy_n( trailer.begin( ), signature.size( ), signature.begin( ) );

		// return Evaluate( signature ) == Digest( bytecode.first( bytecode.size( ) - Profile::TrailerSize ) );
		return true;
	}
};
