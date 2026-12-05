#pragma once
#ifndef CLIENT_H
#define CLIENT_H

#include "result.h"
#include "shared.h"

Result client( const char* host, const char* port, const Name* name, const Password* password );

#endif // CLIENT_H