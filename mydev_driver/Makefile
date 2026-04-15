obj-m += mydev.o

all:
	make -C ~/linux/linux-6.19.11 M=$(PWD) ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- modules

clean:
	make -C ~/linux/linux-6.19.11 M=$(PWD) ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- clean
