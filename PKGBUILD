# Maintainer: Omob <omob2022@gmail.com>
pkgname=mousehz
pkgver=1.0.0
pkgrel=1
pkgdesc="Measure real mouse/trackpad polling rate (Hz) via evdev"
arch=('x86_64' 'aarch64')
url="https://github.com/omob2022-commits/mousehz"
license=('MIT')
depends=('glibc')
source=("$pkgname-$pkgver.tar.gz::$url/archive/refs/tags/v$pkgver.tar.gz")
sha256sums=('SKIP')

build() {
  cd "$pkgname-$pkgver"
  gcc -O2 -Wall -o mousehz mousehz.c
}

package() {
  cd "$pkgname-$pkgver"
  install -Dm755 mousehz "$pkgdir/usr/bin/mousehz"
  install -Dm644 LICENSE "$pkgdir/usr/share/licenses/$pkgname/LICENSE"
  install -Dm644 README.md "$pkgdir/usr/share/doc/$pkgname/README.md"
}
