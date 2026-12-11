obj-m := panel-nhd-fl7703.o

KDIR := /lib/modules/$(shell uname -r)/build
PWD  := $(shell pwd)

PANEL_DTS := vc4-kms-dsi-fl7703-nhd35
CTP_DTS := nhd-ft5426

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean

install: all
	$(MAKE) -C $(KDIR) M=$(PWD) modules
	sudo $(MAKE) -C $(KDIR) M=$(PWD) modules_install
	sudo depmod -a $(shell uname -r)

	sudo dtc -@ -I dts -O dtb -o $(PANEL_DTS).dtbo $(PANEL_DTS).dts	
	sudo dtc -@ -I dts -O dtb -o $(CTP_DTS).dtbo $(CTP_DTS).dts	
	sudo cp $(CTP_DTS).dtbo /boot/firmware/overlays/

