CFLAGS ?= -O2 -Wall -Wextra

sidevold: sidevold.c
	$(CC) $(CFLAGS) $(shell pkg-config --cflags libevdev libsystemd) $< -o $@ $(LDFLAGS) $(shell pkg-config --libs libevdev libsystemd)

test: sidevold
	python3 test.py

install: sidevold
	# Left over from before there was a single service. Can go before the first release.
	systemctl stop 'sidevol@*'
	rm -f /etc/udev/rules.d/90-sidevol.rules /etc/systemd/system/sidevol@.service
	udevadm control --reload
	install -Dm755 sidevold /usr/local/bin/sidevold
	install -Dm755 sidevol /usr/local/bin/sidevol
	install -Dm644 sidevol.service /etc/systemd/system/sidevol.service
	test -e /etc/sidevol.conf || install -Dm644 sidevol.conf /etc/sidevol.conf
	systemctl daemon-reload
	systemctl enable sidevol
	systemctl restart sidevol

uninstall:
	-systemctl disable --now sidevol
	rm -f /etc/systemd/system/sidevol.service /usr/local/bin/sidevol /usr/local/bin/sidevold
	systemctl daemon-reload
	@test ! -e /etc/sidevol.conf || { \
		printf 'Delete your settings (/etc/sidevol.conf) too? [y/N] '; read answer; \
		case $$answer in [yY]*) rm /etc/sidevol.conf; echo 'Settings deleted.' ;; *) echo 'Settings kept.' ;; esac; }

clean:
	rm -f sidevold

.PHONY: test install uninstall clean
