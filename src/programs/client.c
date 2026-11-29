#include "shared.h"

#include <stdio.h>

char buffer[ 10000 ];

int main()
{
	Socket* socket = socket_open( SocketTypeIPv4 );

	socket_connect( socket, &address );

	printf( "Enter message to send the server: " );
	gets_s( buffer, sizeof( buffer ) );

	socket_send( socket, buffer, sizeof( buffer ) );

	socket_recieve( socket, buffer, sizeof( buffer ) );

	printf( "Recieved from the server: \"%s\"\n", buffer );

	socket_close( socket );

	return 0;
}