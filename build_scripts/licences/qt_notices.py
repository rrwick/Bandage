"""Refresh the Linux Qt notices from the matching Qt source installation.

On the Mac with Qt sources and tools installed, run from the checkout:
    python3 build_scripts/licences/qt_notices.py ~/Qt/6.12.1 > build/Qt-6.12.1-linux.txt

Review the selected components against the new Linux kit's qtbase, qtsvg
and qtwayland SPDX files and Wayland CMake inputs before copying the result
here. Keep the release build independent of the source kit and this script.
"""
import json
from pathlib import Path
import subprocess
import sys
from textwrap import dedent
from xml.etree import ElementTree

if len(sys.argv) != 2:
    sys.exit(__doc__)

qt = Path(sys.argv[1]).resolve()
base = qt / 'Src/qtbase'
wayland = qt / 'Src/qtwayland/src'
scanner = qt / 'macos/libexec/qtattributionsscanner'
data = subprocess.check_output([scanner, '--output-format', 'json', base / 'src',
                                base / 'util/gradientgen', qt / 'Src/qtsvg/src', wayland])
entries = {entry['Id']: entry for entry in json.loads(data)}
print(f"""Qt {qt.name} for Linux
Copyright (C) The Qt Company Ltd. and other contributors.
GNU General Public License version 3 (see Bandage-GPL-3.0.txt).

Third-party notices for Qt Base, Qt SVG and Qt Wayland

This software is based in part on the work of the Independent JPEG Group.
Portions of this software are copyright © 2000-2016 The FreeType Project
(https://freetype.org). All rights reserved. Qt uses the FreeType rasterizer
under the FreeType Project License and scaling code derived from Imlib2.""")


def section(title, text):
    print('\n' + '=' * 72 + '\n' + title + '\n')
    print('\n'.join(line.rstrip() for line in text.strip('\n').splitlines()))


# Keep individual copyrights together when the licence text is shared.
groups = {}
for key in """
    aglfn blake2 doubleconversion easing emoji-segmenter forkfd grayraster
    harfbuzz-ng icc-srgb-color-profile libdbus-1-headers libjpeg libpng md4
    md4c md5 opengl-headers opengl-es2-headers pcre2 pcre2-sljit rfc6234
    rhi-miniengine-d3d12-mipmap sha1 sha3_endian sha3_keccak siphash
    smooth-scaling-algorithm tika-mimetypes tinycbor tlexpected
    unicode-character-database unicode-cldr vulkan-xml-spec vulkanmemoryallocator
    webgradients xcb-xinput xserverhelper xsvg appmenu wayland-pointer-gestures-protocol
""".split():
    entry = entries[key]
    credit = entry['Copyright'] or Path(entry['CopyrightFile']).read_text()
    files = entry.get('LicenseFiles') or [entry['LicenseFile']]
    if key == 'grayraster':
        files = [base / 'src/3rdparty/freetype/docs/FTL.TXT']
    terms = '\n\n'.join(Path(f).read_text().strip('\n') for f in files)
    name = entry['Name']
    if credit.strip() not in terms:
        name += '\n' + credit.strip()
    groups.setdefault(terms, []).append(name)

for terms, credits in groups.items():
    title, body = '\n\n'.join(credits + [terms]).split('\n', 1)
    section(title, body)

# The client and its plugins also generate code from protocol XML. Some
# notices (e.g. cursor-shape) have no matching qt_attribution.json entry.
protocols = base / 'src/3rdparty/wayland'
xmls = list((wayland / '3rdparty/protocol/ivi').glob('*.xml'))
xmls.append(wayland / 'extensions/qt-shell-unstable-v1.xml')
for directory in """
    color-management cursor-shape fractional-scale fullscreen-shell
    pointer-warp session-management tablet text-input
    viewporter wayland wlr-data-control wp-primary-selection xdg-*
""".split():
    xmls.extend((protocols / 'protocols').glob(directory + '/**/*.xml'))
xmls.extend((protocols / 'extensions').glob('*.xml'))
for path in sorted(xmls):
    if path.stem in ('brcm', 'libhybris-egl-server-buffer', 'qt-texture-sharing-unstable-v1',
                     'xdg-shell-unstable-v6'):
        continue
    section(path.name, dedent(ElementTree.parse(path).findtext('copyright')).strip())
section('BSD-3-Clause for the Qt Wayland extensions',
        (base / 'LICENSES/BSD-3-Clause.txt').read_text().split('\n', 1)[1])
