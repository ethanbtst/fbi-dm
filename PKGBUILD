# Maintainer: Ethan Bautista
pkgname=fbi-dm-git
pkgver=r0
pkgrel=1
pkgdesc="Framebuffer-based login display manager"
arch=('x86_64')
url="https://git.ethanbtst.ca/fbi-dm"
license=('MIT')
depends=('pam' 'systemd' 'libdrm')
makedepends=('gcc' 'git' 'make' 'libdrm')
provides=("${pkgname%-git}")
conflicts=("${pkgname%-git}")
backup=('etc/fbi-dm/config.ini')
source=("${pkgname%-git}::git+https://git.ethanbtst.ca/fbi-dm")
sha256sums=('SKIP')

pkgver() {
	cd "$srcdir/${pkgname%-git}"
	printf 'r%s.%s\n' "$(git rev-list --count HEAD)" "$(git rev-parse --short HEAD)"
}

build() {
	cd "$srcdir/${pkgname%-git}"
	make CC="${CC:-gcc}" \
		CFLAGS="${CFLAGS} -Wall -Wextra -Iinclude -pthread" \
		LDFLAGS="${LDFLAGS} -pthread"
}

package() {
	cd "$srcdir/${pkgname%-git}"

	install -Dm755 fbi-dm "$pkgdir/usr/bin/fbi-dm"
	install -Dm644 res/config.ini "$pkgdir/etc/fbi-dm/config.ini"
	install -Dm644 res/fbi-dm@.service \
		"$pkgdir/usr/lib/systemd/system/fbi-dm@.service"
	install -dm755 "$pkgdir/etc/fbi-dm/img"
	cp -a img/. "$pkgdir/etc/fbi-dm/img/"
}
