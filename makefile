KERN_VER 	    ?= 4.19.152
VMDIR    	    ?= $(shell realpath vm)
LINXDIR  	    ?= $(shell realpath linux)
DISK_SIZE       ?= 10G

ALPINE_PATH     ?= ${VMDIR}/alpine-virt-3.12.1-aarch64.iso
DISK_PATH		?= ${VMDIR}/disk.img
FLASH_PATH      ?= ${VMDIR}/efi-flash.img
MNT_PATH		?= ${DISK_PATH}.mnt
KERN_PATH		?= ${LINXDIR}/linux-${KERN_VER}
KERN_TAR_PATH   ?= ${LINXDIR}/linux-${KERN_VER}.tar.xz
INITRAM_PATH   	?= ${DISK_PATH}.initramfs.mnt
CONFIG_PATH     ?= $(realpath linux-4.19-aarch64.config)

boot: ${DISK_PATH} ${FLASH_PATH} ${ALPINE_PATH}
	qemu-system-aarch64 \
    	-machine virt,gic-version=max \
    	-s -m 512M -cpu max -smp 4 \
    	-nographic -no-reboot \
    	-drive file=${DISK_PATH},if=none,id=drive0,cache=writeback,format=raw -device virtio-blk,drive=drive0,bootindex=0 \
		-drive file=${ALPINE_PATH},if=none,id=drive1,cache=writeback,format=raw -device virtio-blk,drive=drive1,bootindex=1\
    	-drive file=${FLASH_PATH},format=raw,if=pflash \
		-netdev user,id=vnet,hostfwd=tcp::5555-:22 -device virtio-net-pci,netdev=vnet

${KERN_PATH}/.config: ${KERN_PATH}/Makefile
	cp ${CONFIG_PATH} ${KERN_PATH}/.config

linux: ${KERN_PATH}/arch/arm64/Image.gz
${KERN_PATH}/arch/arm64/Image.gz: ${KERN_PATH}/.config
	$(MAKE) -C ${KERN_PATH} ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- olddefconfig all -j$(shell echo $$(( $(shell nproc) * 2 )))

linux_install: linux
	sudo ./scripts/install-linux.sh ${DISK_PATH} ${MNT_PATH} ${KERN_PATH} ${INITRAM_PATH}

${KERN_TAR_PATH}:
	mkdir -p ${LINXDIR}
	wget -c https://cdn.kernel.org/pub/linux/kernel/v4.x/linux-${KERN_VER}.tar.xz -P ${LINXDIR}
	touch ${KERN_TAR_PATH}

${KERN_PATH}/Makefile: ${KERN_TAR_PATH}
	tar xf ${LINXDIR}/linux-${KERN_VER}.tar.xz -C ${LINXDIR}

deps:
	sudo apt update && sudo apt install -y qemu-system-aarch64 wget ssh xz-utils make gcc-aarch64-linux-gnu gcc flex bison bc

${ALPINE_PATH}: 
	mkdir -p ${VMDIR}
	wget -c http://dl-cdn.alpinelinux.org/alpine/v3.12/releases/aarch64/alpine-virt-3.12.1-aarch64.iso -P ${VMDIR}
	touch ${ALPINE_PATH}

${FLASH_PATH}: 
	mkdir -p ${VMDIR}
	dd if=/dev/zero of=${VMDIR}/efi-flash.img bs=1M count=64
	dd if=/usr/share/qemu-efi-aarch64/QEMU_EFI.fd of=${VMDIR}/efi-flash.img conv=notrunc

${DISK_PATH}:
	mkdir -p ${VMDIR}
	qemu-img create ${DISK_PATH} ${DISK_SIZE}

clean:
	make -C ${KERN_PATH} clean
