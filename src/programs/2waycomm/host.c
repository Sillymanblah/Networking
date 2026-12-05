#include "host.h"
#include "shared.h"

#include <stdlib.h>
#include <string.h>

bool verify( Socket* socket, const Name* room_name, Name* their_name )
{
	static const Block verification_block = CLIENT_BLOCK;
	VerificationHeader ours = { .block = SERVER_BLOCK };
	VerificationHeader theirs;

	if ( socket_recieve( socket, &theirs, sizeof( theirs ) ) != sizeof( theirs ) ) return false;

	if ( memcmp( theirs.block, verification_block, sizeof( Block ) ) != 0 ) return false;

	memcpy( &( ours.name ), room_name, sizeof( Name ) );

	if ( socket_send( socket, &ours, sizeof( ours ) ) != sizeof( ours ) ) return false;

	memcpy( &( their_name ), theirs.name, sizeof( Name ) );

	return true;
}

Result host( const char* port_str, const Name* name, const Password* password )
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

		Name connected_name;
		if ( verify( client, name, &connected_name ) ) handle_communication( client );
		else socket_close( client );
		socket_close( client );

		printf( "Would you like to leave open the host to let another connection in ('y'/'n')?\n" );
		done = getchar() == 'y';
	}

	socket_close( socket );
	return ResultSuccess;
}
