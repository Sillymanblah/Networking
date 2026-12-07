#pragma once
#ifndef LIST_H
#define LIST_H

#include "core.h"

#include "temp.h"

#include <stddef.h>
#include <stdbool.h>

#if defined( __INTELLISENSE__ )
#define typeof( arg ) void
#elif __STDC_VERSION__ < 202311L
#error Invalid C compiler, list.h requires typeof and C23 is when it was introduced.
#endif

#define define_named_list( name, type ) \
typedef struct name##Node name##Node; \
 \
struct name##Node \
{ \
	name##Node* const next; \
	name##Node* const previous; \
	type data; \
}; \
 \
typedef struct name##List \
{ \
	name##Node* const head; \
	name##Node* const tail; \
	const size_t count; \
} name##List; \
 \
typedef struct name##ListIterator \
{ \
	name##List* const list; \
	name##Node* const current; \
	const size_t index; \
} name##ListIterator;

#define define_list( type ) define_named_list( type, type )

typedef struct Node Node;
typedef struct List List;
typedef struct ListIterator ListIterator;

#define ll_sizeof_data( list ) sizeof( ( list )->head->data )
#define ll_typeof_data( list ) typeof( ( list )->head->data )
#define ll_as_list( list ) (List*)( list )
#define ln_as_node( node ) (Node*)( node )

/// @note If the list is created via `calloc` or is otherwise 0-initialized, this is not necessary.
#define empty_ll() { .head = NULL, .tail = NULL, .count = 0 }

CONTAINER_LINK void CONTAINER_CALL destroy_list_and_data( List* list , Destructor destructor );
#define destroy_ll_and_data( list, destructor ) destroy_list_and_data( ll_as_list( list ), destructor )
CONTAINER_LINK void CONTAINER_CALL destroy_list( List* list );
#define destroy_ll( list ) destroy_list( ll_as_list( list ) )

CONTAINER_LINK bool CONTAINER_CALL list_append_data( List* list, size_t item_size, void* data );
#define ll_append_data( list, data ) list_append_data( ll_as_list( list ), ll_sizeof_data( list ), data )
CONTAINER_LINK bool CONTAINER_CALL list_append_construct( List* list, size_t item_size, Constructor constructor, ... );
#define ll_append_construct( list, constructor, ... ) list_append_construct( ll_as_list( list ), ll_sizeof_data( list ), constructor, __VA_ARGS__ )
CONTAINER_LINK bool CONTAINER_CALL list_attempt_append_construct( List* list, size_t item_size, FailableConstructor constructor, ... );
#define ll_attempt_append_construct( list, constructor, ... ) list_attempt_append_construct( ll_as_list( list ), ll_sizeof_data( list ), constructor, __VA_ARGS__ )

CONTAINER_LINK bool CONTAINER_CALL list_prepend_data( List* list, size_t item_size, void* data );
#define ll_prepend_data( list, data ) list_prepend_data( ll_as_list( list ), ll_sizeof_data( list ), data )
CONTAINER_LINK bool CONTAINER_CALL list_prepend_construct( List* list, size_t item_size, Constructor constructor, ... );
#define ll_prepend_construct( list, constructor, ... ) list_prepend_construct( ll_as_list( list ), ll_sizeof_data( list ), constructor, __VA_ARGS__ )
CONTAINER_LINK bool CONTAINER_CALL list_attempt_prepend_construct( List* list, size_t item_size, FailableConstructor constructor, ... );
#define ll_attempt_prepend_construct( list, constructor, ... ) list_attempt_prepend_construct( ll_as_list( list ), ll_sizeof_data( list ), constructor, __VA_ARGS__ )

CONTAINER_LINK bool CONTAINER_CALL list_remove_node_and_data( List* list, Node* node, Destructor destructor );
#define ll_remove_node_and_data( list, node, destructor ) list_remove_node( ll_as_list( list ), ln_as_node( node ), destructor )
CONTAINER_LINK bool CONTAINER_CALL list_remove_first_and_data( List* list, Destructor destructor );
#define ll_remove_first_and_data( list, destructor ) list_remove_first( ll_as_list( list ), destructor )
CONTAINER_LINK bool CONTAINER_CALL list_remove_last_and_data( List* list, Destructor destructor );
#define ll_remove_last_and_data( list, destructor ) list_remove_last( ll_as_list( list ), destructor )

CONTAINER_LINK bool CONTAINER_CALL list_remove_node( List* list, Node* node );
#define ll_remove_node( list, node ) list_remove_node( ll_as_list( list ), ln_as_node( node ) )
CONTAINER_LINK bool CONTAINER_CALL list_remove_first( List* list );
#define ll_remove_first( list ) list_remove_first( ll_as_list( list ) )
CONTAINER_LINK bool CONTAINER_CALL list_remove_last( List* list );
#define ll_remove_last( list ) list_remove_last( ll_as_list( list ) )

void* list_at( List* list, size_t position );
#define ll_at( list, position ) ( ll_typeof_data( list )* ) list_at( ll_as_list( list ), position )

#endif // LIST_H