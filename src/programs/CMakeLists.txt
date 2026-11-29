link_libraries( Networking )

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
