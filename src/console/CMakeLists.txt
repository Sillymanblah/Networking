add_library( Console
    console.c
    console_windows_platform.c
)

target_include_directories( Console
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

if( WIN32 )
    target_link_libraries( Console PRIVATE kernel32 )
endif()

enable_testing()

add_executable( console_test
    test/console_test.c
)

target_link_libraries( console_test
    PRIVATE
    Console
)

add_test( NAME console_test COMMAND console_test )
