#include <stdbool.h>
#include <errno.h>
#include <nss.h>
#include <netdb.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "liblexnet.c" // TODO separate header file

#define BUFFER_SIZE 256

int main(int argc, char** argv) {
    // Check that a single argument was given
    if(argc != 2) return 1;
    char* name = argv[1];

    // Treat the given argument as a name to resolve
    struct in6_addr addr;
    if(!lexnet_resolve(name, &addr, false)) return 1;

    // Print the IPv6 address out
    for(int i=0; i<16; i++) {
	for(int j=1; j>=0; j--) {
		uint8_t nibble = (addr.s6_addr[i] >> (4*j)) & 0xf;
		//printf("%d\n", nibble);
		char hex = nibble2hex(nibble);
		printf("%c", hex);
	}
	printf((i%2==1) && (i != 15) ? ":" : "");
    }
    printf("\n");
    return 0;
}
