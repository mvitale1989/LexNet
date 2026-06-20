#ifndef LIBLEXNET
#define LIBLEXNET

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>
#include <openssl/sha.h>
#include <arpa/inet.h>

#define LEXID_PATH "/run/lexnet/lexid"
#define LEXID_HOSTID_CHARS 16
#define LEXNET_BUFFER_SIZE 256

// Helper to convert hex char to nibble
// Invalid characters return 255
static uint8_t hex2nibble(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// Helper to convert a nibble to hex char
static char nibble2hex(uint8_t c) {
    if (c < 10) return c + '0';
    if (c >= 10 && c <16) return c + 'a' - 10;
    return 0;
}

// Helper to canonicalize DNS names: lowercase and ensure trailing dot
static char* canonicalize(char* dst, const char* src, size_t maxlen) {
    size_t len = strnlen(src, maxlen);
    if(len >= maxlen-2) {
	    // Can't ensure that we can canonicalize, not enough buffer space
	    return 0;
    }
    for (size_t i = 0; i < len; i++) dst[i] = tolower(src[i]);
    if (dst[len-1] != '.') {
        dst[len] = '.';
        dst[len+1] = '\0';
    } else {
        dst[len] = '\0';
    }
    return dst;
}

// Helper to compare two domain names: return zero if both are lexids, and both are under the same lexid_domain
// Assumes that the strings are null-terminated
static int lexid_domain_matches(const char* lexid1, const char* lexid2) {
	return !strcmp(lexid1+LEXID_HOSTID_CHARS+1, lexid2+LEXID_HOSTID_CHARS+1);
}

// Helper to verify that a lexid is valid. Assumes null-char terminated string. Rules:
// - Bottom-level domain component must be a LEXID_HOSTID_CHARS length hex string
// - At least two-level domain (e.g. '$HOSTID.org')
// - No empty domain components
static int lexid_is_valid(const char* lexid_orig) {
	char lexid[LEXNET_BUFFER_SIZE];
	memcpy(lexid, lexid_orig, LEXNET_BUFFER_SIZE);
	char *component = lexid;
	int components_count = 0;
	while(*component != '\0') {
		char *component_end = strchr(component, '.');
		if (component_end == NULL) return 0;
		*component_end = '\0';
		if (components_count == 0) {
			// Check that this component is a valid hostid
			if(strlen(component) != LEXID_HOSTID_CHARS) return 0;
			for(int j=0; j<LEXID_HOSTID_CHARS; j++) {
				if(hex2nibble(component[j]) == 255) return 0;
			}
		} else {
			// Check that each component has nonzero length
			if(strlen(component) == 0) return 0;
		}
		component = component_end + 1;
		components_count++;
	}
	if(components_count < 2) return 0;
	return 1;
}

// Make LEXID_HOSTID_CHARS fit within a uint64_t, to use as the host portion of the network address
// You MUST update this function if you change LEXID_HOSTID_CHARS!
uint64_t lexnet_hostid2hostip(const char *hostid) {
    if (!hostid || strlen(hostid) != LEXID_HOSTID_CHARS) return 0;

    uint64_t hostid_bin = 0;
    for (int i = 0; i < LEXID_HOSTID_CHARS; i++) {
        hostid_bin = (hostid_bin << 4) | hex2nibble(hostid[i]);
    }
    return hostid_bin;
}

uint64_t lexnet_domainid2netip(const char *domainid) {
    if (!domainid) return 0;

    char buf[LEXNET_BUFFER_SIZE];
    canonicalize(buf, domainid, LEXNET_BUFFER_SIZE);

    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256((unsigned char*)buf, strlen(buf), hash);

    // Utilize the hash to assemble the network portion of the IPv6 CIDR
    uint64_t res = 0;
    uint64_t res_prefix = 0xfd; // Local ULA address
    for (int i = 0; i < 7; i++) res = (res << 8) | hash[i];
    res = res | (res_prefix << 56); // Append the first 7 bytes of the hash to the ULA prefix
    return res;
}

// Populate the in6_addr struct with the address, by producing the address and chopping up the network and host parts into it
// Low-level function: assumes that you passed data to it correctly
int lexnet_id2ip(const char *hostid, const char *domainid_canonical, struct in6_addr *out) {
    uint64_t net = lexnet_domainid2netip(domainid_canonical);
    uint64_t host = lexnet_hostid2hostip(hostid);

    for (int i = 0; i < 8; i++) {
        out->s6_addr[i] = (net >> (56 - i * 8)) & 0xFF;
        out->s6_addr[i + 8] = (host >> (56 - i * 8)) & 0xFF;
    }
    return 0;
}

// Entrypoint: give raw domain string, get back
int lexnet_resolve(const char *name, struct in6_addr* addr, bool system_should_match) {
    // Canonicalize the name to resolve, before proceeding
    char name_canonical[LEXNET_BUFFER_SIZE];
    if(!canonicalize(name_canonical, name, LEXNET_BUFFER_SIZE)) return 0;
    if(!lexid_is_valid(name_canonical)) return 0;

    // If system_should_match, we check that the name to lookup is part of the lexnet domain of this system
    // This means that the file at LEXID_PATH should exist already
    if (system_should_match) {
      char lexid[LEXNET_BUFFER_SIZE];
      FILE *f = fopen(LEXID_PATH, "r");
      if (!f) return NSS_STATUS_NOTFOUND;
      if (!fgets(lexid, sizeof(lexid), f)) {
          fclose(f);
          return 0;
      }
      fclose(f);

      // Canonicalize the system lexid, before comparing it
      char lexid_canonical[LEXNET_BUFFER_SIZE];
      lexid[strcspn(lexid, "\n")] = 0;
      if(!canonicalize(lexid_canonical, lexid, LEXNET_BUFFER_SIZE)) return 0;
      if(!lexid_is_valid(lexid_canonical)) return 0;

      // Check if the name you're looking up matches the system lexnet domain
      if(system_should_match && !lexid_domain_matches(name_canonical, lexid_canonical)) return 0;
    }

    // Split the string into hostid+domain
    name_canonical[LEXID_HOSTID_CHARS] = '\0';
    char *lexnet_hostid = name_canonical;
    char *lexnet_domain = name_canonical+LEXID_HOSTID_CHARS+1;

    // Produce the IP out of hostid+domain
    lexnet_id2ip(lexnet_hostid, lexnet_domain, addr);
    return 1;
}

#endif
