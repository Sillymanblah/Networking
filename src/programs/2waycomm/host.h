#pragma once
#ifndef HOST_H
#define HOST_H

#include "result.h"
#include "shared.h"

Result host( const char* port_str, const Name* name, const Password* password );

#endif // HOST_H