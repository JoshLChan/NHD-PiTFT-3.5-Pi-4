obj-m := panel-sitronix-st7703.o

KDIR := /lib/modules/$(shell uname -r)/build
PWD  := $(shell pwd)

PANEL_DTS := vc4-kms-dsi-fl7703-nhd35-overlay
CTP_DTS := nhd-ft5426

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean

install: all
	$(MAKE) -C $(KDIR) M=$(PWD) modules
	sudo $(MAKE) -C $(KDIR) M=$(PWD) modules_install
	sudo depmod -a $(shell uname -r)

	$(PANEL_DTS).dtbo: $(PANEL_DTS).dts
		dtc -@ -I dts -O dtb -o $@ $<
		
	sudo cp $(PANEL_DTS).dtbo /boot/firmware/overlays/

	$(CTP_DTS).dtbo: $(CTP_DTS).dts
		dtc -@ -I dts -O dtb -o $@ $<
		
	sudo cp $(CTP_DTS).dtbo /boot/firmware/overlays/

