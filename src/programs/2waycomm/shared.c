#include "shared.h"

#include <string.h>

void xor_block( Key key, void* buffer, size_t length )
{
	Key local_key = key;
	ptrdiff_t offset = (intptr_t)buffer & 0x07;

	char* iter = buffer;

	if ( offset )
	{
		ptrdiff_t rollover = 0x08 - offset;

		for ( size_t index = 0; index < rollover; ++index )
			iter[ index ] ^= key.raw[ index ];

		memcpy( local_key.raw, key.raw + rollover, offset ); 
		memcpy( local_key.raw + offset, key.raw, rollover );

		iter += rollover;
		length -= rollover;
	}
	else local_key = key;

	size_t operations = length / 8;
	uint64_t* block_iter = (uint64_t*)( iter );
	while ( operations )
	{
		*( block_iter++ ) ^= key.block;
		--operations;
	}

	length &= 0x07;

	for ( size_t index = 0; index < length; ++index )
		iter[ index ] ^= local_key.raw[ index ];
}

void encrypt( Key* key, void* buffer, size_t length )
{
	xor_block( *key, buffer, length );
}

void decrypt( Key* key, void* buffer, size_t length )
{
	xor_block( *key, buffer, length );
}
