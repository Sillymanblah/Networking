#pragma once
#ifndef HOST_H
#define HOST_H

#include "result.h"

#define DEFAULT_PORT 17595
#define DEFAULT_PORT_STRING TO_STRING( DEFAULT_PORT )

Result host( const char* port_str, const char* room, const char* name, const char* password );

#endif // HOST_H