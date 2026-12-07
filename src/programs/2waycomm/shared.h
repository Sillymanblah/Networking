#pragma once
#ifndef SHARED_H
#define SHARED_H

#include <socket.h>

#include <stdio.h>

#define SOCKET_TYPE SocketTypeIPv4

static inline Socket* get_socket()
{
	return socket_open( SOCKET_TYPE );
}

#define MAKE_ADDRESS MAKE_IPV4_ADDRESS

typedef char Block[ 4 ];
typedef char Name[ 32 ];
typedef char Password[ 256 ];

typedef struct Key
{
	uint64_t block;
	char raw[ 8 ];
} Key;

typedef struct VerificationHeader
{
	Block block;
	Name name;
} VerificationHeader;

#define VERIFICATION_FOLLOW_UP_LENGTH 1
#define VERIFICATION_SUCCESS 'S'
#define VERIFICATION_FAILED 'F'
#define VERIFICATION_PASSWORD_REQUIRED 'P'

#define MAX_MESSAGE_LENGTH 500
typedef char Message[ MAX_MESSAGE_LENGTH ];

typedef struct UserMessage
{
	Name user;
	char message[];
} UserMessage;

#define CLIENT_BLOCK { 0xaf, 0x84, 0xb5, 0x1c }
#define SERVER_BLOCK { 0xfa, 0x48, 0x5b, 0xc1 }
#define INITIAL_KEY { 0x96, 0x53, 0x93, 0x56, 0x35, 0x69, 0x39, 0x65 }

void encrypt( Key* key, void* buffer, size_t length );
void decrypt( Key* key, void* buffer, size_t length );

bool verified_send( Socket* socket, const void* buffer, size_t bytes );
bool verified_receive( Socket* socket, void* buffer, size_t bytes );
bool get_name( const char* descriptor, Name* name, const char* optional_arg );
Password* copy_password( Password* password, const char* password_cstr );

#endif // SHARED_H