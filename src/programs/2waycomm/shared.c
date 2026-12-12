#include "shared.h"

#include <string.h>
#include <ctype.h>

void xor_block( Key key, void* buffer, size_t length )
{
	Key local_key = key;
	ptrdiff_t offset = (intptr_t)buffer & 0x07;

	char* iter = buffer;

	if ( offset )
	{
		ptrdiff_t rollover = 0x08 - offset;

		for ( ptrdiff_t index = 0; index < rollover; ++index )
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

bool socket_verified_send( Socket* socket, const void* buffer, size_t bytes )
{
	return socket_send( socket, buffer, bytes ) == bytes;
}

bool socket_verified_receive( Socket* socket, void* buffer, size_t bytes )
{
	return socket_receive( socket, buffer, bytes ) == bytes;
}

static inline bool is_allowed_in_name( char c )
{
	return isalnum( c ) || c == '_' || c == '-';
}

static inline bool accept_name( Name* output, const char* name, size_t length )
{
	size_t count = length >= sizeof( Name ) ? sizeof( Name ) - 1 : length;

	for ( size_t index = 0; index < count; ++index )
	{
		if ( !is_allowed_in_name( name[ index ] ) )
		{
			puts( "Name contains invalid characters, please ensure you use only alphanumerics, dash (-), or underscore (_)." );
			return false;
		}
	}

	if ( count == length )
	{
		memcpy( *output, name, count );
		( *output )[ count ] = '\0';
		return true;
	}

	while ( true )
	{
		char buffer[ 2 ];
		printf( "The name given is too long (max %zu characters), is that ok?\n", sizeof( Name ) - 1 );
		gets_s( buffer, sizeof( buffer ) );

		switch ( buffer[ 0 ] )
		{
			case 'y':
			case 'Y':
				memcpy( *output, name, count );
				( *output )[ count ] = '\0';
				return true;

			case 'n':
			case 'N':
				return false;

			default:
				puts( "Unexpected response, please try again..." );
		}
	}
}

static inline bool prompt_name( const char* descriptor, Name* name )
{
	char buffer[ 35 ];

	while ( true )
	{
		printf( "Please type in a %s (max %zu characters): ", descriptor, sizeof( Name ) - 1 );
		gets_s( buffer, sizeof( buffer ) );

		size_t length = strlen( buffer );
		if ( !length ) return false;

		if ( !accept_name( name, buffer, length ) ) continue;

		return true;
	}
}

bool get_name( const char* descriptor, Name* name, const char* optional_arg )
{
	if ( optional_arg )
	{
		size_t length = strlen( optional_arg );
		if ( accept_name( name, optional_arg, length ) ) return true;
	}

	return prompt_name( descriptor, name );
}

Password* copy_password( Password* password, const char* password_cstr )
{
	if ( !password_cstr ) return NULL;

	size_t length = strlen( password_cstr );
	if ( length >= sizeof( Password ) ) length = sizeof( Password ) - 1;
	memcpy( *password, password_cstr, length );
	( *password )[ length ] = '\0';

	return password;
}
