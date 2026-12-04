ALL: producer consumer

CFLAGS=-Wall -Werror $(shell pkg-config --cflags glib-2.0 rdkafka)
LDLIBS=$(shell pkg-config --libs glib-2.0 rdkafka)