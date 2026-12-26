CFLAGS ?= -O2 -Wall -Wextra

yanses: yanses.c
	$(CC) $(CFLAGS) $(shell pkg-config --cflags libevdev libsystemd) $< -o $@ $(LDFLAGS) $(shell pkg-config --libs libevdev libsystemd)

test: yanses
	python3 test.py

install: yanses
	install -Dm755 yanses /usr/local/bin/yanses
	install -Dm644 yanses@.service /etc/systemd/system/yanses@.service
	install -Dm644 90-yanses.rules /etc/udev/rules.d/90-yanses.rules
	test -e /etc/yanses.conf || install -Dm644 yanses.conf /etc/yanses.conf
	systemctl daemon-reload
	systemctl stop 'yanses@*'
	udevadm control --reload
	udevadm trigger --subsystem-match=input --sysname-match='event*'

uninstall:
	rm -f /etc/udev/rules.d/90-yanses.rules /etc/systemd/system/yanses@.service /usr/local/bin/yanses
	udevadm control --reload
	systemctl stop 'yanses@*'
	systemctl daemon-reload
	@echo "Your settings are kept in /etc/yanses.conf, delete it if you do not need them."

clean:
	rm -f yanses

.PHONY: test install uninstall clean
