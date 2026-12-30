// mxl2jpg language file: English (US)
//
// US English variant. Includes the shared English strings from en.h, then
// defines only the keys whose US spelling differs from UK English:
//   grayscale, binarization, honor, centered, customize, initializ-.
// Placeholders %1/%2... must match zh_CN.h / zh_TW.h one-to-one.
// NOTE: default values / ranges quoted in USAGE_TEXT must stay in sync
//       with the CFG_* settings in config.h.
#pragma once

#include "lang/en.h"

// ---- help (--help) ----
#define USAGE_TEXT \
    "mxl2jpg - MusicXML score -> black & white image/vector converter\n" \
    "\n" \
    "Usage:\n" \
    "  %1 <score files...> [options]\n" \
    "\n" \
    "Supported inputs: .mxl (compressed MusicXML, i.e. ZIP) and .xml / .musicxml (uncompressed MusicXML)\n" \
    "Multiple files can be given at once.\n" \
    "\n" \
    "Options:\n" \
    "  -o, --output <dir>        Output directory (required)\n" \
    "      --dpi <n>             Output resolution in DPI (default 300, range 100~1200)\n" \
    "      --format <list>       Output formats, comma separated: jpg / png / pdf / svg / all (default jpg,png)\n" \
    "                            jpg=grayscale JPEG (lossy)  png=1-bit B&W (lossless)\n" \
    "                            pdf=B&W multi-page document  svg=vector SVG\n" \
    "      --pages <spec>        Convert only selected pages, e.g. 3 / 1-4 / 1,3,5-7 (default all)\n" \
    "      --quality <n>         JPEG quality 0-100 (default 95)\n" \
    "      --threshold <n>       Binarization threshold 0-255 (default 128)\n" \
    "      --paper <size>        Paper size: auto / a6 / a5 / a4 / a3 / a2 / a1 / a0 (default auto)\n" \
    "                            auto=pick A6~A0 by content (incl. landscape), A0 max;\n" \
    "                            a fixed size stays fixed (portrait by default); layout is\n" \
    "                            shrunk automatically when content does not fit\n" \
    "                            layout scale floor is 10% (cannot go lower); if it still\n" \
    "                            does not fit, output is clipped with a warning\n" \
    "      --orientation <dir>   Paper orientation: portrait|landscape (or p|l, default portrait)\n" \
    "                            only applies to a fixed --paper size; auto picks orientation\n" \
    "      --force               Force conversion: do not refuse when auto-shrink would go\n" \
    "                            below the warn threshold (default 50%); warning is always\n" \
    "                            shown and cannot be disabled; the threshold is configurable\n" \
    "                            via scale-warn-threshold in conf/mxl2jpg.conf (10~100);\n" \
    "                            the 10% scale floor is fixed\n" \
    "      --page-width <n>      Page width in 0.1mm (default: source declaration or A4 2100;\n" \
    "                            auto mode grows to a standard size up to A0 when needed;\n" \
    "                            an explicit value stays fixed, range 100~12000)\n" \
    "      --page-height <n>     Page height in 0.1mm (default: source declaration or A4 2970; same as above)\n" \
    "      --no-mono             Keep grayscale anti-aliasing, skip binarization\n" \
    "      --watermark <file>     Overlay a tiled logo watermark; forces RGB output\n" \
    "                            and disables binarization\n" \
    "      --watermark-opacity <n>  Watermark opacity 0-100 (default 20)\n" \
    "      --watermark-scale <n>    Logo width as % of page width 1-100 (default 15)\n" \
    "      --threads <n>         Parallel rasterization threads (default 0 = auto by cores; 1 = serial; range 0~256)\n" \
    "      --simd <mode>         SIMD acceleration: auto/scalar/avx2/avx512 (default auto = highest\n" \
    "                            supported by CPU; warns and falls back if unsupported)\n" \
    "      --breaks <mode>       Pagination: auto|encoded|line|none|smart (default: follow the XML)\n" \
    "                            default: honor page-break marks if present; otherwise no\n" \
    "                            page breaks (single page)\n" \
    "                            none=no breaks/wraps, continuous single system, page sized\n" \
    "                            to content (paper settings ignored)\n" \
    "      --no-reflow           Skip line-spacing reflow, keep original spacing\n" \
    "      --page-number <mode>  Page numbers: none|header|footer|both (default none)\n" \
    "                            header=top-right in the header; footer=bottom-centered\n" \
    "                            (same as Word's default layout)\n" \
    "  -h, --help                Show this help\n" \
    "  -v, --version             Show version\n" \
    "\n" \
    "Output naming: single page -> <name>.jpg/.png/.svg ; multi-page -> <name>-p01, <name>-p02 ... (pdf is always one file)\n" \
    "\n" \
    "Config file: the install conf/ directory ships the template mxl2jpg.conf.default;\n" \
    "to customize, copy it to conf/mxl2jpg.conf and edit (UI language, fonts, the\n" \
    "defaults above, layout defaults, resource limits, scale warn threshold).\n" \
    "Fonts (music-font / text-font) must be placed in the install fonts/ directory;\n" \
    "the config takes file names only. Environment variables MXL2JPG_<KEY>\n" \
    "(e.g. MXL2JPG_LANGUAGE / MXL2JPG_DPI) override the config (Docker friendly).\n" \
    "Priority: CLI > environment > config file > built-in defaults. See README.\n"

// ---- entry point (main.cpp) ----
#define LOG_QTSVG_INIT_FAIL "QtSvg initialization failed: %1"

// ---- conversion pipeline (convert.cpp) ----
#define PAGENUM_BOTH "header top-right + footer centered"
#define PAGENUM_FOOTER "footer centered"

// ---- rendering / rasterization (render.cpp, svgraster.cpp) ----
#define ERR_PAINTER_INIT "QPainter initialization failed"
#define ERR_GRAY_ALLOC "cannot allocate %1x%2 grayscale image"