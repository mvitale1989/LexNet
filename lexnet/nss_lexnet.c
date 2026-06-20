#include <stdbool.h>
#include <errno.h>
#include <nss.h>
#include <netdb.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "liblexnet.c" // TODO separate header file

#define BUFFER_SIZE 256

enum nss_status _nss_lexnet_gethostbyname4_r(
    const char *name,
    struct gaih_addrtuple **pat,
    char *buffer, size_t buflen,
    int *errnop, int *h_errnop,
    int32_t *ttlp)
{
    // Feed he requested name to lexnet_resolve
    struct in6_addr addr;
    if(!lexnet_resolve(name, &addr, true)) return NSS_STATUS_NOTFOUND;

    // Fill glibc result structures
    struct gaih_addrtuple *tuple = (struct gaih_addrtuple *)buffer;
    if (buflen < sizeof(struct gaih_addrtuple)) {
        *errnop = ERANGE;
        return NSS_STATUS_TRYAGAIN;
    }

    tuple->next = NULL;
    tuple->name = (char *)name;
    tuple->family = AF_INET6;
    tuple->scopeid = 0;
    memcpy(tuple->addr, &addr, 16);

    *pat = tuple;
    return NSS_STATUS_SUCCESS;
}

// Stubs for legacy lookups
enum nss_status _nss_lexnet_gethostbyname2_r(const char *name, int af, ...) {
    return NSS_STATUS_NOTFOUND;
}
