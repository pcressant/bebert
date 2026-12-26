CC ?= cc
PKG_CONFIG ?= pkg-config
PREFIX ?= /usr/local
SYSCONFDIR ?= $(PREFIX)/etc
DESTDIR ?=
CFLAGS ?= -O2 -g
# Les tables phonétiques utilisent des octets signés.
CFLAGS += -std=c11 -Wall -Wextra -fsigned-char
SPEECHD_CFLAGS ?= -I$(shell $(PKG_CONFIG) --variable=includedir speech-dispatcher)
SPEECHD_LIBS ?= -L$(shell $(PKG_CONFIG) --variable=libdir speech-dispatcher) -lspeechd_module
XML_CFLAGS ?= $(shell $(PKG_CONFIG) --cflags libxml-2.0)
XML_LIBS ?= $(shell $(PKG_CONFIG) --libs libxml-2.0)
COEUR = src/voix.c src/formant.c src/phonetique.c src/text.c
ENTETES = $(wildcard src/*.h)
SAN = -O2 -fsanitize=address,undefined
LOTS = t-voix-1 t-voix-2 t-voix-3 t-voix-4
.PHONY: all test install clean $(LOTS) t-text t-module-a t-module-b
all: build/parler build/sd_bebert
build:
	mkdir -p $@
# La console ne dépend que de la bibliothèque standard.
build/parler: tools/parler.c $(COEUR) $(ENTETES) | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -Isrc tools/parler.c $(COEUR) $(LDFLAGS) -lm -o $@
build/sd_bebert: src/module.c $(COEUR) $(ENTETES) | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SPEECHD_CFLAGS) $(XML_CFLAGS) -Isrc/compat src/module.c $(COEUR) $(LDFLAGS) $(SPEECHD_LIBS) $(XML_LIBS) -lm -o $@
build/check_voix: tests/check_voix.c $(COEUR) $(ENTETES) | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SAN) -Isrc tests/check_voix.c $(COEUR) -lm -o $@
build/check_text: tests/check_text.c src/text.c src/text.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SAN) -Isrc tests/check_text.c src/text.c -o $@
# Parties indépendantes : make -j7 test
test: $(LOTS) t-text t-module-a t-module-b
$(LOTS): t-voix-%: build/check_voix
	./build/check_voix 75 $*
t-text: build/check_text
	./build/check_text
t-module-a: build/sd_bebert
	python3 tests/test_module.py -k stop -k pause -k mark -k Startup
t-module-b: build/sd_bebert
	python3 tests/test_module.py -k voice -k volume -k setting -k multiline -k rate -k special -k punctuation -k identical -k literal -k numbers -k modul -k first_audio
install: all
	install -Dm755 build/sd_bebert $(DESTDIR)$(PREFIX)/libexec/bebert/sd_bebert
	install -Dm755 build/parler $(DESTDIR)$(PREFIX)/bin/bebert
	install -Dm644 config/bebert.conf $(DESTDIR)$(SYSCONFDIR)/speech-dispatcher/modules/bebert.conf
	install -d $(DESTDIR)$(PREFIX)/share/licenses/bebert
	install -m644 upstream/LICENSE-* PROVENANCE.md $(DESTDIR)$(PREFIX)/share/licenses/bebert/
clean:
	rm -rf build
