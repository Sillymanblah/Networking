#pragma once
#ifndef CONTAINERS_CORE_H
#define CONTAINERS_CORE_H

#include "linkage.h"

#if defined( CONTAINER_DLL )
	#if defined( CONTAINER_BUILD )
		#define CONTAINER_LINK EXPORT_LINKAGE
	#else
		#define CONTAINER_LINK IMPORT_LINKAGE
	#endif
#else
	#define CONTAINER_LINK STATIC_LINKAGE
#endif

#define CONTAINER_CALL CALLING_CONVENTION

#endif // CONTAINERS_CORE_H