KERN_VER 	    ?= 4.19.152
VMDIR           ?= vm
VENDORDIR       ?= vendor
DISK_SIZE       ?= 10G
THREADS         ?= $(shell echo $$(( $(shell nproc) * 2 ))) # = nproc * 2

R_VMDIR    	    := $(shell realpath ${VMDIR})
R_VENDORDIR  	:= $(shell realpath ${VENDORDIR})

ALPINE_PATH     := ${R_VMDIR}/alpine-virt-3.12.1-aarch64.iso
DISK_PATH		:= ${R_VMDIR}/disk.img
FLASH_PATH      := ${R_VMDIR}/efi-flash.img
MNT_PATH		:= ${DISK_PATH}.mnt
KERN_PATH		:= ${R_VENDORDIR}/linux-${KERN_VER}
KERN_TAR_PATH   := ${R_VENDORDIR}/linux-${KERN_VER}.tar.xz
INITRAM_PATH   	:= ${DISK_PATH}.initramfs.mnt
CONFIG_PATH     := $(shell realpath linux-4.19-aarch64.config)
MOD_PATH        := $(shell realpath src/kernel)
USER_PATH       := $(shell realpath src/user)
EXMPL_PATH      := $(shell realpath src/examples)
KERN_IMGGZ_PATH := ${KERN_PATH}/arch/arm64/boot/Image.gz
LIBWASM_PATH    := ${R_VENDORDIR}/wasmtime-v0.20.0-aarch64-linux-c-api/

.PHONY:
boot: ${DISK_PATH} ${FLASH_PATH} ${ALPINE_PATH}
	qemu-system-aarch64 \
    	-machine virt,gic-version=max \
    	-s -m 512M -cpu max -smp 4 \
    	-nographic -no-reboot \
    	-drive file=${DISK_PATH},if=none,id=drive0,cache=writeback,format=raw -device virtio-blk,drive=drive0,bootindex=0 \
		-drive file=${ALPINE_PATH},if=none,id=drive1,cache=writeback,format=raw -device virtio-blk,drive=drive1,bootindex=1\
    	-drive file=${FLASH_PATH},format=raw,if=pflash \
		-netdev user,id=vnet,hostfwd=tcp::5555-:22 -device virtio-net-pci,netdev=vnet

.PHONY:
build-module: ${KERN_PATH}/Makefile
	$(MAKE) -C $(KERN_PATH) M=$(MOD_PATH) ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- modules -j${THREADS}


.PHONY:
build-user: ${LIBWASM_PATH}/lib/libwasmtime.a
	for i in $(shell find ${USER_PATH} -name makefile | xargs --no-run-if-empty dirname); do \
		$(MAKE) CC=aarch64-linux-gnu-gcc LIBWASM_PATH=${LIBWASM_PATH} -C $$i; \
	done

.PHONY:
build-examples:
	for i in $(shell find ${EXMPL_PATH} -name makefile | xargs --no-run-if-empty dirname); do \
		$(MAKE) -C $$i; \
	done

.PHONY:
build: build-module build-user build-examples

${KERN_PATH}/.config: ${KERN_PATH}/Makefile ${CONFIG_PATH}
	cp ${CONFIG_PATH} ${KERN_PATH}/.config
	$(MAKE) -C ${KERN_PATH} ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- olddefconfig -j${THREADS}

.PHONY: linux

linux: ${KERN_IMGGZ_PATH}
${KERN_IMGGZ_PATH}: ${KERN_PATH}/.config
	$(MAKE) -C ${KERN_PATH} ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- all -j${THREADS}

.PHONY:
linux_install: linux ${DISK_PATH}
	sudo ./scripts/install-linux.sh ${DISK_PATH} ${MNT_PATH} ${KERN_PATH} ${INITRAM_PATH}

${KERN_TAR_PATH}:
	mkdir -p ${R_VENDORDIR}
	wget -c https://cdn.kernel.org/pub/linux/kernel/v4.x/linux-${KERN_VER}.tar.xz -P ${R_VENDORDIR}
	touch ${KERN_TAR_PATH}

${KERN_PATH}/Makefile: ${KERN_TAR_PATH}
	tar xf ${R_VENDORDIR}/linux-${KERN_VER}.tar.xz -C ${R_VENDORDIR}
	touch ${KERN_PATH}/Makefile

.PHONY:
deps:
	sudo apt update && sudo apt install -y qemu-system-aarch64 wget ssh xz-utils make gcc-aarch64-linux-gnu gcc flex bison bc g++ libncurses5-dev texinfo cscope gdb-multiarch
	(cd /tmp && wget -c https://github.com/WebAssembly/wasi-sdk/releases/download/wasi-sdk-11/wasi-sdk_11.0_amd64.deb &&\
		sudo apt install -y ./wasi-sdk_11.0_amd64.deb)
	(cd /tmp && wget -c https://github.com/WebAssembly/wabt/releases/download/1.0.19/wabt-1.0.19-ubuntu.tar.gz && tar xzvf wabt-1.0.19-ubuntu.tar.gz && sudo cp -r wabt-1.0.19/* /usr/local/)

${ALPINE_PATH}: 
	mkdir -p ${R_VMDIR}
	wget -c http://dl-cdn.alpinelinux.org/alpine/v3.12/releases/aarch64/alpine-virt-3.12.1-aarch64.iso -P ${R_VMDIR}
	touch ${ALPINE_PATH}

${FLASH_PATH}: 
	mkdir -p ${R_VMDIR}
	dd if=/dev/zero of=${FLASH_PATH} bs=1M count=64
	dd if=/usr/share/qemu-efi-aarch64/QEMU_EFI.fd of=${FLASH_PATH} conv=notrunc

${DISK_PATH}:
	mkdir -p ${R_VMDIR}
	qemu-img create ${DISK_PATH} ${DISK_SIZE}

.PHONY:
clean:
	$(MAKE) -C $(KERN_PATH) M=$(MOD_PATH) ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- clean -j${THREADS}
	for i in $(shell find ${USER_PATH} ${EXMPL_PATH} -name makefile | xargs --no-run-if-empty dirname); do \
		$(MAKE) clean -C $$i; \
	done

.PHONY:
linux_clean:
	$(MAKE) -C ${KERN_PATH} clean -j${THREADS}

.PHONY:
gdb:
	(cd ${KERN_PATH} && gdb-multiarch -ex "target remote localhost:1234" -ex "add-auto-load-safe-path ${KERN_PATH}" \
		-ex "source ${KERN_PATH}/vmlinux-gdb.py" ${KERN_PATH}/vmlinux)

.PHONY:
copy:
	find src/kernel/ -type f \( -name *.ko -or -executable \) | xargs -I {} --no-run-if-empty ./scripts/tovm {} /root/  || true
	find src/user -type f \( -executable \) | xargs -I {} --no-run-if-empty ./scripts/tovm {} /root/  || true

	./scripts/sshvm mkdir -p /root/examples/
	find src/examples/ -type f \( -name *.wasm -or -executable \) | xargs -I {} --no-run-if-empty ./scripts/tovm {} /root/examples/  || true

${KERN_PATH}/cscope.out: ${KERN_PATH}/Makefile
	$(MAKE) -C ${KERN_PATH} ARCH=arm64 COMPILED_SOURCE=1 cscope

.PHONY:
cscope: ${KERN_PATH}/cscope.out
	(cd ${KERN_PATH} && cscope)

.PHONY:
docs_deps:
	sudo apt update && sudo apt install -y pandoc texlive-latex-recommended texlive-fonts-recommended

.PHONY: docs
docs:
	for i in $(shell find docs -name makefile | xargs --no-run-if-empty dirname); do \
		$(MAKE) -C $$i; \
	done

.PHONY:
.ONESHELL:
wasmtime_deps:
	sudo apt update && sudo apt install -y curl git gcc-aarch64-linux-gnu build-essential

	curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh -s -- -y
	source ${HOME}/.cargo/env
	rustup default nightly
	cargo install cargo-xbuild
	rustup component add rust-src

${R_VENDORDIR}/wasmtime/Cargo.toml:
	git clone https://github.com/bytecodealliance/wasmtime ${R_VENDORDIR}/wasmtime \
		--depth 1 --recurse-submodules --shallow-submodules

.PHONY:
wasmtime: ${R_VENDORDIR}/wasmtime/Cargo.toml
	(cd ${R_VENDORDIR}/wasmtime &&\
		cargo xbuild --release -p wasmtime-c-api --target aarch64-unknown-none)

.PHONY:
comdb: .vscode/compile_commands.json

.vscode/compile_commands.json:
	python3 scripts/generate_compdb.py -O ${PWD} -E ${KERN_PATH} -D .vscode

${R_VENDORDIR}/wasmtime-v0.20.0-aarch64-linux-c-api.tar.xz:
	wget -c https://github.com/bytecodealliance/wasmtime/releases/download/v0.20.0/wasmtime-v0.20.0-aarch64-linux-c-api.tar.xz \
 		-P ${R_VENDORDIR}

${LIBWASM_PATH}/lib/libwasmtime.a: ${R_VENDORDIR}/wasmtime-v0.20.0-aarch64-linux-c-api.tar.xz
	tar xf ${R_VENDORDIR}/wasmtime-v0.20.0-aarch64-linux-c-api.tar.xz -C ${R_VENDORDIR}
	touch ${LIBWASM_PATH}/lib/libwasmtime.a
