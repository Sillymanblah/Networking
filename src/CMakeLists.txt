add_subdirectory( console )

add_library( Networking
	STATIC
	socket.c
	list.c
)

target_link_libraries( Networking
	Ws2_32.dll
)

target_include_directories( Networking
	INTERFACE
	${CMAKE_CURRENT_SOURCE_DIR}
)

add_subdirectory( programs )
