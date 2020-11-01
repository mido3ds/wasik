CFLAGS = -Wall -g -I${LIBWASM_PATH}/include -L${LIBWASM_PATH}/lib -lwasmtime -lpthread -ldl -lm

all: wexec

.PHONY: clean

clean:
	-rm -f *~ *.o wexec