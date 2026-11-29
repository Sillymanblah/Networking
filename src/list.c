#include "list.h"

#include <malloc.h>
#include <string.h>
#include <stdarg.h>

typedef struct Node
{
	Node* next;
	Node* previous;
	char data[];
} Node;

struct List
{
	Node* head;
	Node* tail;
	size_t count;
};

struct ListIterator
{
	List* const list;
	Node* const current;
	const size_t index;
};

void destroy_list_and_data( List* list, Destructor destructor )
{
	Node* node = list->head;
	Node* next;

	while ( node != NULL )
	{
		next = node->next;
		destructor( node->data );
		free( node );
		node = next;
	}

	*list = (List) empty_ll();
}

void destroy_list( List* list )
{
	Node* node = list->head;
	Node* next;

	while ( node != NULL )
	{
		next = node->next;
		free( node );
		node = next;
	}

	*list = (List) empty_ll();
}

static inline Node* create_empty_node( size_t item_size )
{
	return calloc( 1, sizeof( Node ) + item_size );
}

static inline void list_append( List* list, Node* node )
{
	if ( list->tail != NULL )
	{
		list->tail->next = node;
		node->previous = list->tail;
	}
	else list->head = node;

	list->tail = node;

	++( list->count );
}

bool list_append_data( List* list, size_t item_size, void* data )
{
	Node* node = create_empty_node( item_size );
	if ( node == NULL ) return false;

	memcpy( node->data, data, item_size );

	list_append( list, node );

	return true;
}

bool list_append_construct( List* list, size_t item_size, Constructor constructor, ... )
{
	Node* node = create_empty_node( item_size );
	if ( node == NULL ) return false;

	va_list args;
	va_start( args, constructor );

	constructor( node->data, args );

	list_append( list, node );

	return true;
}

bool list_attempt_append_construct( List* list, size_t item_size, FailableConstructor constructor, ... )
{
	Node* node = create_empty_node( item_size );
	if ( node == NULL ) return false;

	va_list args;
	va_start( args, constructor );

	if ( !constructor( node->data, args ) )
	{
		free( node );
		return false;
	}

	list_append( list, node );

	return true;
}

static inline void list_prepend( List* list, Node* node )
{
	if ( list->head != NULL )
	{
		list->head->previous = node;
		node->next = list->head;
	}
	else list->tail = node;

	list->head = node;

	++( list->count );
}

bool list_prepend_data( List* list, size_t item_size, void* data )
{
	Node* node = create_empty_node( item_size );
	if ( node == NULL ) return false;

	memcpy( node->data, data, item_size );

	list_prepend( list, node );

	return true;
}

bool list_prepend_construct( List* list, size_t item_size, Constructor constructor, ... )
{
	Node* node = create_empty_node( item_size );
	if ( node == NULL ) return false;

	va_list args;
	va_start( args, constructor );

	constructor( node->data, args );

	list_prepend( list, node );

	return true;
}

bool list_attempt_prepend_construct( List* list, size_t item_size, FailableConstructor constructor, ... )
{
	Node* node = create_empty_node( item_size );
	if ( node == NULL ) return false;

	va_list args;
	va_start( args, constructor );

	if ( !constructor( node->data, args ) )
	{
		free( node );
		return false;
	}

	list_prepend( list, node );

	return true;
}

static inline bool list_detach_node( List* list, Node* node )
{
	if ( list->head == NULL || node == NULL ) return false;

	Node* next = node->next;
	Node* previous = node->previous;
	Node** next_set;
	Node** previous_set;

	if ( node == list->head ) next_set = &( list->head );
	else if ( previous == NULL ) return false;
	else next_set = &( previous->next );

	if ( node == list->tail ) previous_set = &( list->tail );
	else if ( next == NULL ) return false;
	else previous_set = &( next->previous );

	*next_set = next;
	*previous_set = previous;
	--( list->count );

	return true;
}

bool list_remove_node_and_data( List* list, Node* node, Destructor destructor )
{
	if ( !list_detach_node( list, node ) ) return false;

	destructor( node->data );
	free( node );

	return true;
}

bool list_remove_first_and_data( List* list, Destructor destructor )
{
	Node* node = list->head;

	/// It is easier to just pass the head to be detached (which handles the single list case cleanly),
	/// instead of having us here write the full, move head, move tail/previous depending on if we had previous.
	if ( !list_detach_node( list, node ) ) return false;

	destructor( node->data );
	free( node );

	return true;
}

bool list_remove_last_and_data( List* list, Destructor destructor )
{
	Node* node = list->tail;

	/// It is easier to just pass the head to be detached (which handles the single list case cleanly),
	/// instead of having us here write the full, move head, move tail/previous depending on if we had previous.
	if ( !list_detach_node( list, node ) ) return false;

	destructor( node->data );
	free( node );

	return true;
}

bool list_remove_node( List* list, Node* node )
{
	if ( !list_detach_node( list, node ) ) return false;

	free( node );

	return true;
}

bool list_remove_first( List* list )
{
	Node* node = list->head;

	/// It is easier to just pass the head to be detached (which handles the single list case cleanly),
	/// instead of having us here write the full, move head, move tail/previous depending on if we had previous.
	if ( !list_detach_node( list, node ) ) return false;

	free( node );

	return true;
}

bool list_remove_last( List* list )
{
	Node* node = list->tail;

	/// It is easier to just pass the head to be detached (which handles the single list case cleanly),
	/// instead of having us here write the full, move head, move tail/previous depending on if we had previous.
	if ( !list_detach_node( list, node ) ) return false;

	free( node );

	return true;
}

void* list_at( List* list, size_t position )
{
	if ( position > list->count ) return NULL;

	Node* node;
	size_t index;
	if ( list->count - position > position )
	{
		node = list->head;
		index = 0;
		while ( index != position )
		{
			node = node->next;
			++index;
		}
	}
	else
	{
		node = list->tail;
		index = list->count - 1;
		while ( index != position )
		{
			node = node->previous;
			--index;
		}
	}

	return node->data;
}