#ifndef DEFAULT_H
#define DEFAULT_H

#define STRINGIFY( value ) #value
#define TO_STRING( macro ) STRINGIFY( macro )

#define DEFAULT_PORT 17595
#define DEFAULT_PORT_STRING TO_STRING( DEFAULT_PORT )

#endif // DEFAULT_H