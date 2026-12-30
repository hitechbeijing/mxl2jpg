# Third-Party Notices

mxl2jpg links against and/or redistributes the following third-party components.
Their copyrights remain with their respective owners. This file lists the
component, version, license, and where the local license text lives, as required
by the respective licenses.

## Verovio

- **Component**: Verovio — music engraving engine
- **Version**: 6.5.0 (with local patches applied at configure time, see `patches/`)
- **Upstream**: https://github.com/rism-digital/verovio
- **License**: GNU Lesser General Public License v3.0 (LGPL-3.0)
- **Local license text**:
  - `licenses/verovio/LGPL-3.0.txt` — the LGPLv3 additional permissions
  - `licenses/verovio/GPL-3.0.txt` — the GPLv3 text that LGPLv3 incorporates
- **Copyright**: Copyright (c) Authors and others / RISM Digital
- **Modifications**: mxl2jpg maintains local adaptations as patches in `patches/`
  (`0001-svg-empty-glyph-outline.patch`, `0002-musicxml-credit-title.patch`). The
  modified Verovio sources are distributed under LGPL-3.0; the corresponding source
  is upstream Verovio 6.5.0 plus the patches in this repository.

Verovio's own embedded third-party components (HarfBuzz, Google WOFF2, Brotli, Bravura,
Tinos, nlohmann/json, midifile, miniz-cpp, pugixml, Surge tuning library, and others) are
covered by Verovio's own notices in the upstream `THIRD_PARTY_NOTICES.md`.

## Qt

- **Component**: Qt 6 (Core, Gui, Concurrent, Xml, Svg)
- **Version**: 6.8.6
- **Upstream**: https://www.qt.io
- **License**: LGPL-3.0 (The Qt Company additionally offers GPL-3.0 and commercial
  licensing options)
- **Usage**: dynamically linked — the `Qt6*.dll` / `libQt6*.so*` shared libraries are
  shipped alongside the binary rather than statically linked in
- **Copyright**: Copyright (C) 2025 The Qt Company Ltd. and its contributors

## Fonts

| Component | License | Local license text |
|---|---|---|
| Bravura (SMuFL music font) | SIL Open Font License 1.1 | https://openfontlicense.org |
| Noto Sans CJK SC (text font) | SIL Open Font License 1.1 | https://openfontlicense.org |