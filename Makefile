CFLAGS ?= -O2 -Wall -Wextra

yansesd: yansesd.c
	$(CC) $(CFLAGS) $(shell pkg-config --cflags libevdev libsystemd) $< -o $@ $(LDFLAGS) $(shell pkg-config --libs libevdev libsystemd)

test: yansesd
	python3 test.py

install: yansesd
	install -Dm755 yansesd /usr/local/bin/yansesd
	install -Dm755 yanses /usr/local/bin/yanses
	install -Dm644 yanses@.service /etc/systemd/system/yanses@.service
	install -Dm644 90-yanses.rules /etc/udev/rules.d/90-yanses.rules
	test -e /etc/yanses.conf || install -Dm644 yanses.conf /etc/yanses.conf
	systemctl daemon-reload
	systemctl stop 'yanses@*'
	udevadm control --reload
	udevadm trigger --subsystem-match=input --sysname-match='event*'

uninstall:
	rm -f /etc/udev/rules.d/90-yanses.rules /etc/systemd/system/yanses@.service /usr/local/bin/yanses /usr/local/bin/yansesd
	udevadm control --reload
	systemctl stop 'yanses@*'
	systemctl daemon-reload
	@test ! -e /etc/yanses.conf || { \
		printf 'Delete your settings (/etc/yanses.conf) too? [y/N] '; read answer; \
		case $$answer in [yY]*) rm /etc/yanses.conf; echo 'Settings deleted.' ;; *) echo 'Settings kept.' ;; esac; }

clean:
	rm -f yansesd

.PHONY: test install uninstall clean
