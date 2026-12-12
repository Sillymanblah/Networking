#pragma once
#ifndef SOCKET_H
#define SOCKET_H

#include "list.h"

#include <stdbool.h>
#include <stdint.h>

typedef enum SocketType
{
	SocketTypeIPv4 = 1,
	SocketTypeIPv6 = 2,
} SocketType;

typedef struct IPv4Address
{
	uint8_t parts[ 4 ];
} IPv4Address;

typedef struct IPv6Address
{
	uint16_t parts[ 8 ];
} IPv6Address;

typedef struct SocketAddress
{
	SocketType type;
	uint16_t port;
	union
	{
		IPv4Address ipv4;
		IPv6Address ipv6;
	};
} SocketAddress;

#define MAKE_IPV4( byte1, byte2, byte3, byte4 ) \
	{ .parts = { byte1, byte2, byte3, byte4 } }

#define MAKE_IPV4_ADDRESS( byte1, byte2, byte3, byte4, ip_port ) \
	{ .type = SocketTypeIPv4, .port = ip_port, .ipv4 = MAKE_IPV4( byte1, byte2, byte3, byte4 ) }

#define MAKE_IPV6( word1, word2, word3, word4, word5, word6, word7, word8 ) \
	{ .parts = { word1, word2, word3, word4, word5, word6, word7, word8 } }

#define MAKE_IPV6_ADDRESS( word1, word2, word3, word4, word5, word6, word7, word8, ip_port ) \
	{ .type = SocketTypeIPv6, .port = ip_port, .ipv4 = MAKE_IPV6( word1, word2, word3, word4, word5, word6, word7, word8 ) }

define_list( SocketAddress );

SocketAddressList socket_address_query( SocketType type, const char* host_address, const char* service_port );

typedef struct Socket Socket;

typedef struct Packet
{
	/// @brief The data block itself.
	char* data;

	/// @brief The size/length of the data block in bytes.
	size_t length;
} Packet;

Socket* socket_open( SocketType type );
bool socket_bind( Socket* socket, const SocketAddress* address );
bool socket_listen( Socket* socket, int backlog );
Socket* socket_accept( Socket* socket );
bool socket_connect( Socket* socket, const SocketAddress* address );
size_t socket_send( Socket* socket, const void* buffer, size_t bytes );
size_t socket_receive( Socket* socket, void* buffer, size_t bytes );
bool socket_verified_send( Socket* socket, const void* buffer, size_t bytes );
bool socket_verified_receive( Socket* socket, void* buffer, size_t bytes );
bool socket_send_packet( Socket* socket, const Packet* packet );
bool socket_receive_packet( Socket* socket, Packet* packet );
bool socket_close( Socket* socket );

#endif // SOCKET_H