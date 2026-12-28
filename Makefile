CFLAGS = -std=c11 -O2 -Wall -Wextra

msi-rgb: msi_rgb.c
	$(CC) $(CFLAGS) $< -o $@ -lhidapi-hidraw

install: msi-rgb
	install -Dm755 msi-rgb /usr/local/bin/msi-rgb
	install -Dm644 99-msi-mystic.rules /etc/udev/rules.d/99-msi-mystic.rules
	udevadm control --reload-rules && udevadm trigger

clean:
	rm -f msi-rgb

.PHONY: install clean
