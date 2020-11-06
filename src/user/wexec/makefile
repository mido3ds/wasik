CFLAGS = -Wall -g -I${LIBWASM_PATH}/include -L${LIBWASM_PATH}/lib -lwasmtime -lpthread -ldl -lm -static

wexec: wexec.c 
	$(CC) $^ $(CFLAGS) -o $@
	
.PHONY: clean

clean:
	-rm -f *~ *.o wexec
