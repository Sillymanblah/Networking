#pragma once
#ifndef SHARED_H
#define SHARED_H

#include <socket.h>

#include <stdio.h>

Socket* get_socket()
{
	return socket_open( SocketTypeIPv4 );
}

#define MAKE_ADDRESS MAKE_IPV4_ADDRESS

typedef char Block[ 4 ];
typedef struct Key
{
	uint64_t block;
	char raw[ 8 ];
} Key;

typedef struct VerificationHeader
{
	Block block;
	Key key;
	char name[ 32 ];
	char password[ 256 ];
} VerificationHeader;

typedef struct VerificationResult
{
	Key ours;
	Key theirs;
} VerificationResult;

#define KNOWN_BLOCK { 0xaf, 0x84, 0xb5, 0x1c }
#define INITIAL_KEY { 0x96, 0x53, 0x93, 0x56, 0x35, 0x69, 0x39, 0x65 }

void encrypt( Key* key, void* buffer, size_t length );
void decrypt( Key* key, void* buffer, size_t length );

#endif // SHARED_H