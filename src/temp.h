#pragma once
#ifndef TEMP_H
#define TEMP_H

#include <stdbool.h>
#include <stdarg.h>
#include <math.h>

#define DELAYED_EVAL( macro_part, macro_other, ... ) macro_part##macro_other( __VA_ARGS__ )

#define GET_ARG_VALUES( arg_type, arg_name, ... ) DELAYED_EVAL( GET_ARG, _VALUES, __VA_ARGS__ )

#define create_args_constructor( return_type, constructor_name, item_type, ... ) \
return_type construct_name##_args( item_type item, va_list args ) \
{ \
	GET_ARG_VALUES( __VA_ARGS__ ) \
	return constructor_name( item, GET_ARG_NAMES( __VA_ARGS__ ) ) \
}

typedef void ( *Destructor )( void* item );
typedef void ( *Constructor )( void* item, va_list args );
typedef bool ( *FailableConstructor )( void* item, va_list args );

#define TYPE_SAME( expression, type ) _Generic( expression, type: 1, default: 0 )
#define FUNCTION_SAME( function_expression, function_ptr ) TYPE_SAME( ( typeof( function_expression )* ) 0, function_ptr )

#define get_va_arg( args, type, name ) type name = va_arg( args, type );

#endif // TEMP_H