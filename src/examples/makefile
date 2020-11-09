CC=/opt/wasi-sdk/bin/clang
CFALGS=--sysroot=/opt/wasi-sdk/share/wasi-sysroot/ -Wall

all: hello-wasi.wasm big-loop.wasm simple-callback.wasm

%.wasm: %.wat
	wat2wasm $^ -o $@

%.wasm: %.c
	$(CC) $(CFALGS) $^ -o $@

clean:
	-rm *.wasm

.PHONY: clean