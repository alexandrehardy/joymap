# Disable -Werror if there are compile errors 
CFLAGS+=-Wall -Werror -g
all: loadmap reserve_js

loadmap: loadmap.o dictionary.o mapparser.o programparser.o validkeys.o events.o vm.o devices.o config.o daemon.o file.o
	$(CC) -g -o loadmap loadmap.o dictionary.o mapparser.o programparser.o validkeys.o events.o vm.o devices.o config.o daemon.o file.o

reserve_js: reserve_js.o config.o daemon.o
	$(CC) -g -o reserve_js reserve_js.o config.o daemon.o

clean:
	rm -f reserve_js reserve_js.o loadmap loadmap.o dictionary.o mapparser.o programparser.o validkeys.o events.o vm.o devices.o config.o daemon.o file.o

install: loadmap reserve_js
	cp loadmap /usr/local/bin
	cp reserve_js /usr/local/sbin
