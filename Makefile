CFLAGS ?= -O2 -Wall -Wextra
prefix = /usr/local
unitdir = /etc/systemd/system

sidevold: sidevold.c
	$(CC) $(CFLAGS) $(shell pkg-config --cflags libevdev libsystemd) $< -o $@ $(LDFLAGS) $(shell pkg-config --libs libevdev libsystemd)

test: sidevold
	python3 test.py

# Only copies the files, the packages use it too.
files: sidevold
	install -Dm755 sidevold $(DESTDIR)$(prefix)/bin/sidevold
	install -Dm755 sidevol $(DESTDIR)$(prefix)/bin/sidevol
	install -Dm644 sidevol.service $(DESTDIR)$(unitdir)/sidevol.service
	sed -i 's|/usr/local/|$(prefix)/|' $(DESTDIR)$(unitdir)/sidevol.service
	test -e $(DESTDIR)/etc/sidevol.conf || install -Dm644 sidevol.conf $(DESTDIR)/etc/sidevol.conf

install: files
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

# Built on an old Ubuntu, so that the package runs on newer systems too. Ends up in dist/.
deb:
	mkdir -p dist
	docker run --rm -v "$(CURDIR)":/src:ro -v "$(CURDIR)/dist":/out ubuntu:22.04 sh -ec ' \
		export DEBIAN_FRONTEND=noninteractive; \
		apt-get update -q; \
		apt-get install -qy --no-install-recommends build-essential debhelper pkg-config libevdev-dev libsystemd-dev; \
		mkdir /b; cp -r /src /b/sidevol; cd /b/sidevol; \
		dpkg-buildpackage -us -uc -b; \
		cp ../*.deb /out; chown --reference=/out /out/*.deb'

clean:
	rm -f sidevold

.PHONY: test files install deb uninstall clean
