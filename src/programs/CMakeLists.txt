link_libraries( Networking Console )

add_executable( Server
	server.c
)

add_executable( Client
	client.c
)

add_executable( Bidirectional_Communication
	2waycomm.c
	2waycomm/client.c
	2waycomm/host.c
	2waycomm/shared.c
)

add_executable( Display_Test
	2waycomm/display_test.c
	2waycomm/display.c
)

add_executable( temp
	2waycomm/display.h
)