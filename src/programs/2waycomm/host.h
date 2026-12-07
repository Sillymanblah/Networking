#pragma once
#ifndef HOST_H
#define HOST_H

#include "result.h"

Result host( const char* port_str, const char* room, const char* name, const char* password );

#endif // HOST_H