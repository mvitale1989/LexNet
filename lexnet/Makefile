PREFIX ?= /usr/local
PKG_CONFIG ?= pkg-config

# TODO consider static compilation, to remove runtime dependencies
CC ?= gcc
PKG_CONFIG ?= pkg-config
CFLAGS += $(shell $(PKG_CONFIG) --cflags openssl)
LDFLAGS += $(shell $(PKG_CONFIG) --libs openssl)

OUT_LIB_NAME := libnss_lexnet.so.2
OUT_EXEC_NAME := lexnet-resolve

.PHONY: all
all: $(OUT_LIB_NAME) $(OUT_EXEC_NAME)

$(OUT_LIB_NAME): nss_lexnet.c liblexnet.c
	$(CC) -fPIC -shared -o $@ $< $(CFLAGS) $(LDFLAGS) -Wl,-soname,$@

$(OUT_EXEC_NAME): lexnet_resolve.c liblexnet.c
	$(CC) -o $@ $< $(CFLAGS) $(LDFLAGS)

.PHONY: clean
clean:
	rm $(OUT_EXEC_NAME)
	rm $(OUT_LIB_NAME)

# To install on base system: /usr/lib/x86_64-linux-gnu/
.PHONY: install
install: $(OUT_LIB_NAME)
	install -D -t $(PREFIX)/lib/ $(OUT_LIB_NAME)
	install -D -m 0755 -t $(PREFIX)/bin/ $(OUT_EXEC_NAME) scripts/*
