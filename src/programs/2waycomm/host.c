#include "host.h"
#include "shared.h"

#include <stdlib.h>
#include <string.h>

const char* verify( Socket* socket, const char* name, const char* password )
{
	VerificationHeader ours = { .block = KNOWN_BLOCK, .key = INITIAL_KEY, .name = name, .password = "" };
	VerificationHeader theirs;

	if ( socket_recieve( socket, &theirs, sizeof( theirs ) ) != sizeof( theirs ) ) return NULL;

	decrypt( &theirs, sizeof( theirs ) );

	if ( theirs.block != ours.block ) return NULL;
	
	if ( strcmp( theirs.password, password ) != 0 ) return NULL;

	set_key( &( theirs.key ) );

	encrypt( &( ours.block ), sizeof( ours ) );

	if ( socket_send( socket, &ours, sizeof( ours ) ) != sizeof( ours ) ) return NULL;

	return theirs.name;
}

Result host( const char* port_str )
{
	char* end;
	uint64_t port = strtol( port_str, &end, 10 );
	if ( *end != '\0' || port > USHRT_MAX )
	{
		puts( "Invalid port provided to \"host\"" );
		return ResultBadArg;
	}

	Socket* socket = get_socket();
	SocketAddress address = MAKE_ADDRESS( 0, 0, 0, 0, (uint16_t)port );

	if ( !socket_bind( socket, &address ) )
	{
		socket_close( socket );
		return ResultFailure;
	}

	if ( !socket_listen( socket, 3 ) )
	{
		socket_close( socket );
		return ResultFailure;
	}

	bool done = false;

	while ( !done )
	{
		Socket* client = socket_accept( socket );

		const char* connected_name = verify( client );
		if ( connected_name ) communicate( client );

		socket_close( client );

		printf( "Would you like to leave open the host to let another connection in ('y'/'n')?\n" );
		done = getchar() == 'y';
	}

	socket_close( socket );
	return ResultSuccess;
}
