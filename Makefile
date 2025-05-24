# Disable -Werror if there are compile errors
CFLAGS+=-Wall -Werror -g
all: loadmap reserve_js joymap_blocker.so joymap_blocker.i386.so

loadmap: loadmap.o dictionary.o mapparser.o programparser.o validkeys.o events.o vm.o devices.o config.o daemon.o file.o
	$(CC) -lm -g -o loadmap loadmap.o dictionary.o mapparser.o programparser.o validkeys.o events.o vm.o devices.o config.o daemon.o file.o

reserve_js: reserve_js.o config.o daemon.o
	$(CC) -g -o reserve_js reserve_js.o config.o daemon.o

joymap_blocker.so: joymap_blocker.c
	$(CC) -g -rdynamic -shared -fPIC -ldl -o joymap_blocker.so joymap_blocker.c

joymap_blocker.i386.so: joymap_blocker.c
	$(CC) -m32 -g -rdynamic -shared -fPIC -ldl -o joymap_blocker.i386.so joymap_blocker.c

clean:
	rm -f reserve_js reserve_js.o loadmap loadmap.o dictionary.o mapparser.o programparser.o validkeys.o events.o vm.o devices.o config.o daemon.o file.o joymap_blocker.so joymap_blocker.o joymap_blocker.i386.so

install: loadmap reserve_js joymap_blocker.i386.so joymap_blocker.so
	cp loadmap /usr/local/bin
	cp reserve_js /usr/local/sbin
	cp joymap_blocker.i386.so /usr/local/lib/joymap_blocker.so
	cp joymap_blocker.so /usr/local/lib64
