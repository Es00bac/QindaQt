# QQ_Term 0.3.2 installed on qinda

- User directly requested the retry after changing sudo authentication.
- Exact command: python3 tools/qinda-sync packages '=gui-apps/qqterm-0.3.2'.
- Exit 0: Portage reports Completed (1 of 1) gui-apps/qqterm-0.3.2::qindaqt.
- Source a431eb6d96792c1faa9b4df1af9700630560245f, overlay cb6edcf;
  QindaTK subslot 18 unchanged. No other package was selected or merged.
- Actual MAKEOPTS -j24 -l24 was inherited unchanged; no configuration override.

## Installed evidence

- /usr/bin/qqterm --version: 0.3.2, exit 0.
- portageq match / '=gui-apps/qqterm-0.3.2': gui-apps/qqterm-0.3.2, exit 0.
- Installed ebuild retains the exact accepted source pin.
- Signed package: /var/cache/binpkgs/gui-apps/qqterm/qqterm-0.3.2-1.gpkg.tar.
- Portage gpkg(verify_signature=True)._verify_binpkg(): exit 0, signatures and
  checksums verified for the complete binary package.
- Installed executable SHA256:
  bfbdc0b9471f34c9cba68868b7e01100134b24842df494926a37190aef62f27b.
- Binary package SHA256:
  78059e7e1c5065b1e599f197a191d1d427944388a9148dd65d88de740f0b7a9b.
- Installed application smoke: fresh --new-instance under a private D-Bus,
  private XDG config/data/cache/runtime roots, offscreen software rendering.
  Runs 50,000-line output, clear/home and sentinel commands, then exits 7.
  Expected and actual status 7; wrapper exit 0; elapsed 1.823 seconds.
- The private runtime/config root is removed after the smoke. No live user's
  shell input, clipboard or terminal lifetime was changed by it.
- Logs remain in the ignored application build/viewport directory:
  portage-install-retry.log, binpkg-verification.log, installed-smoke.json.

## Adoption and limits

The cursor/scroll geometry and rendering repair is installed. Existing QQ_Term
processes keep their loaded code; qqterm --new-instance opens the installed
version without ending older shells/jobs. No live terminal was restarted.

The six previously accepted application regression groups still describe the
same production source. No unnecessary broad rerun or delegated model review
was added. The existing engine reflow/logical-copy and full-parity limits remain
open. This receipt covers qinda; it does not claim a laptop installation.
