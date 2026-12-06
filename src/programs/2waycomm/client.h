#pragma once
#ifndef CLIENT_H
#define CLIENT_H

#include "result.h"

Result client( const char* host, const char* port, const char* name, const char* password );

#endif // CLIENT_H