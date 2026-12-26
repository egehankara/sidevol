CFLAGS ?= -O2 -Wall -Wextra

sidevold: sidevold.c
	$(CC) $(CFLAGS) $(shell pkg-config --cflags libevdev libsystemd) $< -o $@ $(LDFLAGS) $(shell pkg-config --libs libevdev libsystemd)

test: sidevold
	python3 test.py

install: sidevold
	install -Dm755 sidevold /usr/local/bin/sidevold
	install -Dm755 sidevol /usr/local/bin/sidevol
	install -Dm644 sidevol@.service /etc/systemd/system/sidevol@.service
	install -Dm644 90-sidevol.rules /etc/udev/rules.d/90-sidevol.rules
	test -e /etc/sidevol.conf || install -Dm644 sidevol.conf /etc/sidevol.conf
	systemctl daemon-reload
	systemctl stop 'sidevol@*'
	udevadm control --reload
	udevadm trigger --subsystem-match=input --sysname-match='event*'

uninstall:
	rm -f /etc/udev/rules.d/90-sidevol.rules /etc/systemd/system/sidevol@.service /usr/local/bin/sidevol /usr/local/bin/sidevold
	udevadm control --reload
	systemctl stop 'sidevol@*'
	systemctl daemon-reload
	@test ! -e /etc/sidevol.conf || { \
		printf 'Delete your settings (/etc/sidevol.conf) too? [y/N] '; read answer; \
		case $$answer in [yY]*) rm /etc/sidevol.conf; echo 'Settings deleted.' ;; *) echo 'Settings kept.' ;; esac; }

clean:
	rm -f sidevold

.PHONY: test install uninstall clean
