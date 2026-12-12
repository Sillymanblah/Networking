#include "socket.h"

#include <winsock2.h>
#include <ws2ipdef.h>
#include <ws2tcpip.h>

#include <malloc.h>
#include <stdarg.h>

#ifndef max 
#define max( a, b ) ( ( ( a ) > ( b ) ) ? ( a ) : ( b ) )
#endif max

#ifndef min 
#define min( a, b ) ( ( ( a ) < ( b ) ) ? ( a ) : ( b ) )
#endif min

#define CAP_INT( value ) (int)( min( value, INT_MAX ) )
#define MY_SOCKTYPE SOCK_STREAM
#define MY_PROTOCOL IPPROTO_TCP
#define MY_FLAGS 0

WSADATA startup_data;

static inline bool wsa_started()
{
	static bool started = false;
	if ( started ) return true;

	if ( WSAStartup( MAKEWORD( 2, 2 ), &startup_data ) != 0 ) return false;

	atexit( WSACleanup );
	return started = true;
}

int socket_type_to_address_family( SocketType type )
{
	switch ( type )
	{
		case SocketTypeIPv4: return AF_INET;
		case SocketTypeIPv6: return AF_INET6;
		default: return -1;
	}
}

SocketType socket_type_from_address_family( int af )
{
	switch ( af )
	{
		case AF_INET: return SocketTypeIPv4;
		case AF_INET6: return SocketTypeIPv6;
		default: return -1;
	}
}

bool socket_address_from_address_info( SocketAddress* address, const ADDRINFOA* address_info )
{
	SocketType type = socket_type_from_address_family( address_info->ai_family );

	switch ( type )
	{
		case SocketTypeIPv4:
		{
			if ( address_info->ai_addrlen != sizeof( SOCKADDR_IN ) ) return false;

			SOCKADDR_IN* addr = (SOCKADDR_IN*)( address_info->ai_addr );
			memcpy( address->ipv4.parts, &( addr->sin_addr ), sizeof( IPv4Address ) );
			address->port = ntohs( addr->sin_port );

			address->type = SocketTypeIPv4;

			return true;
		}

		case SocketTypeIPv6:
		{
			if ( address_info->ai_addrlen != sizeof( SOCKADDR_IN6 ) ) return false;

			SOCKADDR_IN6* addr = (SOCKADDR_IN6*)( address_info->ai_addr );
			for ( size_t index = 0; index < 8; ++index )
				address->ipv6.parts[ index ] = ntohs( addr->sin6_addr.u.Word[ index ] );
			address->port = ntohs( addr->sin6_port );

			address->type = SocketTypeIPv6;

			return true;
		}

		default:
		{
			return false;
		}
	}
}

bool va_socket_address_from_ai( SocketAddress* address, va_list args )
{
	return socket_address_from_address_info( address, va_arg( args, const ADDRINFOA* ) );
}

SocketAddressList socket_address_query( SocketType type, const char* host_address, const char* service_port )
{
	SocketAddressList addresses = empty_ll();

	if ( !wsa_started() ) return addresses;

	int address_family = socket_type_to_address_family( type );
	if ( type == 0 ) address_family = 0;
	if ( address_family == -1 ) return addresses;

	ADDRINFOA hints =
	{
		.ai_family = address_family,
		.ai_flags = MY_FLAGS,
		.ai_protocol = MY_PROTOCOL,
		.ai_socktype = MY_SOCKTYPE,
	};

	ADDRINFOA* result;
	if ( getaddrinfo( host_address, service_port, &hints, &result ) != 0 ) return addresses;

	while ( result )
	{
		if ( !ll_attempt_append_construct( &addresses, va_socket_address_from_ai, result ) )
		{
			while ( addresses.count ) ll_remove_first( &addresses );
			return addresses;
		}

		result = result->ai_next;
	}

	return addresses;
}

struct Socket
{
	SocketType type;
	SOCKET os_socket;
};

Socket* socket_open( SocketType type )
{
	if ( !wsa_started() ) return NULL;

	int address_family = socket_type_to_address_family( type );
	if ( address_family == -1 ) return NULL;

	Socket* socket = malloc( sizeof( Socket ) );
	if ( !socket ) return NULL;

	if ( ( socket->os_socket = WSASocketW( address_family, MY_SOCKTYPE, MY_PROTOCOL, NULL, 0, WSA_FLAG_OVERLAPPED ) ) == INVALID_SOCKET )
	{
		int error = WSAGetLastError();
		LPSTR error_msg;

		FormatMessageA(
			FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
			NULL,
			error,
			MAKELANGID( LANG_NEUTRAL, SUBLANG_DEFAULT ),
			(LPSTR)( &error_msg ),
			0,
			NULL
		);
		LocalFree( error_msg );

		free( socket );
		return NULL;
	}
	socket->type = type;

	return socket;
}

bool socket_bind( Socket* socket, const SocketAddress* address )
{
	if ( socket->type != address->type ) return false;

	switch ( address->type )
	{
		case SocketTypeIPv4:
		{
			SOCKADDR_IN addr;
			addr.sin_family = AF_INET;
			addr.sin_port = htons( address->port );

			memcpy( &( addr.sin_addr ), &( address->ipv4 ), sizeof( IPv4Address ) );

			return bind( socket->os_socket, (SOCKADDR*)( &addr ), sizeof( addr ) ) != SOCKET_ERROR;
		}

		case SocketTypeIPv6:
		{
			SOCKADDR_IN6 addr;
			addr.sin6_flowinfo = 0;
			addr.sin6_scope_id = 0;
			addr.sin6_family = AF_INET6;
			addr.sin6_port = htons( address->port );

			for ( size_t index = 0; index < 8; ++index )
				addr.sin6_addr.u.Word[ index ] = htons( address->ipv6.parts[ index ] );

			return bind( socket->os_socket, (SOCKADDR*)( &addr ), sizeof( addr ) ) != SOCKET_ERROR;
		}

		default:
		{
			return false;
		}
	}
}

bool socket_listen( Socket* socket, int backlog )
{
	return listen( socket->os_socket, backlog ) != SOCKET_ERROR;
}

Socket* socket_accept( Socket* socket )
{
	Socket* accepted = malloc( sizeof( Socket ) );
	if ( !accepted ) return NULL;

	if ( ( accepted->os_socket = accept( socket->os_socket, NULL, NULL ) ) == INVALID_SOCKET )
	{
		free( accepted );
		return NULL;
	}

	accepted->type = socket->type;

	return accepted;
}

bool socket_connect( Socket* socket, const SocketAddress* address )
{
	if ( socket->type != address->type ) return false;

	switch ( address->type )
	{
		case SocketTypeIPv4:
		{
			SOCKADDR_IN addr;
			addr.sin_family = AF_INET;
			addr.sin_port = htons( address->port );

			memcpy( &( addr.sin_addr ), &( address->ipv4 ), sizeof( IPv4Address ) );

			return connect( socket->os_socket, (SOCKADDR*)( &addr ), sizeof( addr ) ) != SOCKET_ERROR;
		}

		case SocketTypeIPv6:
		{
			SOCKADDR_IN6 addr;
			addr.sin6_family = AF_INET6;
			addr.sin6_flowinfo = 0;
			addr.sin6_scope_id = 0;
			addr.sin6_port = htons( address->port );

			for ( size_t index = 0; index < 8; ++index )
				addr.sin6_addr.u.Word[ index ] = htons( address->ipv6.parts[ index ] );

			return connect( socket->os_socket, (SOCKADDR*)( &addr ), sizeof( addr ) ) != SOCKET_ERROR;
		}

		default:
		{
			return false;
		}
	}
}

static bool send_size( Socket* socket, size_t bytes )
{
	size_t size_block = htonll( bytes );
	return send( socket->os_socket, (const char*)( &size_block ), sizeof( size_t ), MY_FLAGS ) == sizeof( size_t );
}

static size_t do_send( Socket* socket, const void* buffer, size_t bytes )
{
	size_t remaining = bytes;
	while ( remaining )
	{
		int count = CAP_INT( remaining );
		int result = send( socket->os_socket, buffer, count, MY_FLAGS );
		if ( result == SOCKET_ERROR ) break;
		remaining -= result;
	}
	return bytes - remaining;
}

static size_t receive_size( Socket* socket )
{
	size_t size_block;
	if ( recv( socket->os_socket, (char*)( &size_block ), sizeof( size_t ), MY_FLAGS ) != sizeof( size_t ) ) return 0;

	return ntohll( size_block );
}

static size_t do_receive( Socket* socket, void* buffer, size_t bytes )
{
	size_t remaining = bytes;
	while ( remaining )
	{
		int count = CAP_INT( remaining );
		int result = recv( socket->os_socket, buffer, count, MY_FLAGS );
		if ( result == SOCKET_ERROR ) break;
		remaining -= result;
	}
	return bytes - remaining;
}

size_t socket_send( Socket* socket, const void* buffer, size_t bytes )
{
	if ( !bytes ) return 0;

	if ( !send_size( socket, bytes ) ) return 0;

	return do_send( socket, buffer, bytes );
}

size_t socket_receive( Socket* socket, void* buffer, size_t bytes )
{
	if ( !bytes ) return 0;

	size_t length = receive_size( socket );
	if ( !length ) return 0;

	length = ntohll( length );

	return do_receive( socket, buffer, min( length, bytes ) );
}

bool socket_verified_send( Socket* socket, const void* buffer, size_t bytes )
{
	if ( !bytes ) return true;

	size_t length = receive_size( socket );
	if ( !send_size( socket, bytes ) )
		return false;

	return do_send( socket, buffer, length ) == length;
}

bool socket_verified_receive( Socket* socket, void* buffer, size_t bytes )
{
	if ( !bytes ) return true;

	size_t length = receive_size( socket );
	if ( length != bytes )
		return false;

	return do_receive( socket, buffer, length ) == length;
}

bool socket_send_packet( Socket* socket, Packet* packet )
{
	if ( !( packet->length ) ) return true;

	if ( !send_size( socket, packet->length ) ) return false;
	return do_send( socket, packet->data, packet->length ) == packet->length;
}

bool socket_receive_packet( Socket* socket, Packet* packet )
{
	size_t length = packet->length = receive_size( socket );
	if ( !length ) return false;

	void* data = malloc( length );
	if ( !data ) return false;

	if ( do_receive( socket, data, length ) != length )
	{
		free( data );
		return false;
	}

	packet->data = data;

	return true;
}

bool socket_close( Socket* socket )
{
	if ( closesocket( socket->os_socket ) == SOCKET_ERROR ) return false;

	free( socket );
	return true;
}
