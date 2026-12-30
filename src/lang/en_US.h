// mxl2jpg language file: English
//
// Selected when building the language library (one of zh_CN.h / zh_TW.h / en_US.h).
// All user-visible text (help/errors/warnings/log) lives here.
// Placeholders %1/%2... must match zh_CN.h / zh_TW.h one-to-one.
// NOTE: default values / ranges quoted in USAGE_TEXT must stay in sync
//       with the CFG_* settings in config.h.
#pragma once

// ---- common prefixes ----
#define ERR_PREFIX "[ERROR] %1"
#define WARN_PREFIX "[WARNING] %1"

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

// ---- CLI parsing (cli.cpp) ----
#define ERR_MISSING_VALUE "%1 requires a value"
#define ERR_NEED_INT "%1 requires an integer, got: %2"
#define ERR_OUT_OF_RANGE "%1 out of range (%2~%3): %4"
#define ERR_BAD_PAPER "invalid --paper value: %1 (supported: auto/a6/a5/a4/a3/a2/a1/a0)"
#define ERR_BAD_ORIENT "invalid --orientation value: %1 (choose portrait|landscape or p|l)"
#define ERR_BAD_BREAKS "invalid --breaks value: %1 (supported: none/auto/line/smart/encoded)"
#define ERR_BAD_SIMD "invalid --simd value: %1 (supported: auto/scalar/avx2/avx512)"
#define WARN_SIMD_FALLBACK "[warning] CPU/OS does not support SIMD level %1; fell back to %2"
#define LOG_SIMD_LEVEL "SIMD pixel kernel: %1 (requested %2)"
#define ERR_BAD_PAGENUM "invalid --page-number value: %1 (choose none|header|footer|both)"
#define ERR_UNKNOWN_OPT "unknown option: %1"
#define ERR_BAD_FORMAT "unsupported output format: %1 (choose jpg / png / pdf / svg / all)"
#define ERR_EMPTY_FORMAT "--format did not select any valid format"
#define ERR_NO_INPUT "no input score file specified (.mxl / .xml / .musicxml)"
#define ERR_NO_OUTPUT "missing -o/--output directory"
#define ERR_ORIENT_NEEDS_PAPER "--orientation only applies with a fixed --paper size (auto mode picks orientation automatically)"
#define PROMPT_OVERWRITE "The following input files share the same output file name (baseName) and would overwrite each other:\n%1\nContinue and overwrite? (y/N): "

// ---- config file (appconf / cli.cpp) ----
#define WARN_CONF_BAD_VALUE "[WARNING] Config %1: invalid value \"%3\" for key %2; using the default"
#define WARN_CONF_UNKNOWN_KEY "[WARNING] Config %1: unknown key %2 (ignored)"
#define WARN_CONF_ORIENT_IGNORED "[WARNING] Config %1: orientation=landscape requires a fixed paper size (paper is auto); ignored"
#define WARN_ENV_BAD_VALUE "[WARNING] Environment variable %1 has invalid value \"%2\"; ignored (see conf/mxl2jpg.conf.default for valid values; font keys accept a file name inside the install fonts/ directory only)"
#define WARN_CONF_MISSING "[WARNING] Config file %1 (from MXL2JPG_CONF) does not exist or cannot be opened; falling back to built-in defaults"
#define ERR_FONT_PATH_ILLEGAL "[ERROR] Font setting accepts a file name only (no path): key %1 has value \"%2\" which contains a path; font files must be placed in the program's fonts/ directory, so provide just the file name (e.g. Bravura.otf, NotoSansCJKsc-Regular.otf)"

// ---- entry point (main.cpp) ----
#define ERR_RASTER_UNAVAILABLE "[ERROR] Image generation component unavailable; verify the program files are complete (see log)"
#define LOG_QTSVG_INIT_FAIL "QtSvg initialization failed: %1"
#define LOG_CPP_EXCEPTION "C++ exception: %1"
#define LOG_CPP_EXCEPTION_UNKNOWN "unhandled C++ exception"
#define LOG_DLL_MISSING "shared library (DLL) not found; exiting silently"
#define LOG_SEH_EXCEPTION "unhandled exception (0x%1)"

// ---- conversion pipeline (convert.cpp) ----
#define ERR_FILE_NOT_FOUND "[ERROR] File not found: %1"
#define LOG_NO_DATA_DIR "Verovio resource directory (data/fonts) not found. Provide the data directory or set VEROVIO_DATA."
#define LOG_BRAVURA_REG_FAIL "Bravura.otf/Leipzig registration failed; falling back to fonts inside data."
#define LOG_RESOURCE_PATH_FAIL "SetResourcePath returned false (resource path: %1)"
#define LOG_MUSIC_FONT_MISSING "Music font missing: no Bravura.woff2 in the data directory."
#define LOG_MUSIC_FONT_CORRUPT "Music font corrupt: data/fonts/Bravura.woff2 exists but cannot be parsed (file corrupt or incomplete)."
#define LOG_MUSIC_FONT_UNAVAILABLE "Music font unavailable (Bravura.otf and data Bravura.woff2 missing or corrupt); cannot render music symbols, exiting."
#define ERR_MUSIC_FONT_UNAVAILABLE "[ERROR] Music font unavailable (Bravura.otf and data Bravura.woff2 missing or corrupt); cannot render music symbols"
#define WARN_CONF_MUSIC_FONT_BAD "[WARNING] Configured music font %1 is not a valid font file (cannot parse); falling back to the default music font"
#define LOG_CJK_REG_FAIL "CJK font registration failed: %1"
#define WARN_CONF_TEXT_FONT_BAD "[WARNING] Configured text font %1 is not a valid font file (cannot parse); ignoring it"
#define WARN_TEXT_FONT_MISSING "[WARNING] Text font unavailable (bundled Noto Sans CJK SC not found); lyrics, titles and text marks in the score cannot be rendered correctly onto the image"
#define PROMPT_NO_TEXT_FONT "Text cannot be rendered correctly onto the image; continue anyway? (y/N): "
#define LOG_TEXT_FONT_UNAVAILABLE "Text font unavailable (bundled Noto Sans CJK SC not found and conf text-font/env var did not provide a valid font)."
#define WARN_XML_TRUNCATED "[WARNING] The score XML looks truncated (parsing ended early: %1); only the portion read so far may be rendered and the result may be incomplete."
#define LOG_OPTIONS_FAIL "Failed to apply Verovio options; continuing with defaults."
#define LOG_MXL_EXTRACT_FAIL ".mxl root document extraction failed; falling back to Verovio built-in unpacking (source layout/page-break marks unavailable)."
#define ERR_LOAD_FAIL "[ERROR] Cannot read score: %1 (see log)"
#define LOG_LOAD_FAIL "Failed to load score: %1\nVerovio log: %2"
#define LOG_ENCODED_BREAKS "Explicit page-break marks detected in source; laying out with source pagination"
#define PAPER_LANDSCAPE_SUFFIX "-L"
#define LOG_PAPER_FIXED "Paper fixed: %1 (%2×%3 mm)"
#define LOG_PAPER_AUTO_INIT "Auto paper: initial size %1 (%2×%3 mm)"
#define LOG_NONE_BREAKS_GEOM "breaks=none: continuous single-system output, page sized to content %1×%2 mm (--paper/--page-* ignored)"
#define LOG_AUTO_GROW "Auto paper round %1: enlarged to %2 (%3×%4 mm)"
#define LOG_SCALE_FLOOR "Auto paper: layout scale reached the 10% floor (cannot go lower); content may still not fit, keeping current state"
#define ERR_TOO_SMALL "[ERROR] Content exceeds %1; it would require shrinking the layout to %2% (below the warn threshold of %3%, the notation would be too small to read). Conversion refused. Use a larger paper (e.g. --paper a3/a2/a1/a0 or auto, or --orientation landscape), or add --force to allow further shrinking (warning always shown; the threshold is configurable via scale-warn-threshold in conf/mxl2jpg.conf under the install directory, the 10% scale floor is fixed)."
#define PAPER_CHOSEN "the selected paper"
#define PAPER_MAX_A0 "the maximum size (A0)"
#define LOG_FORCE_SCALE_WARN "[WARNING] Layout shrunk to %1% (below the warn threshold of %2%); text may be too small to read (--force allowed this; warning cannot be disabled)"
#define LOG_AUTO_SHRINK "Auto paper round %1: content does not fit %2; layout shrunk to %3%"
#define WARN_SINGLE_PAGE_EXTEND "[WARNING] Content too large: page height extended to %2 mm at the minimum scale of %1% to keep everything on a single page (no page-break marks in the XML, so no page breaks; exceeds the A0 standard size)."
#define WARN_CLIPPED "[WARNING] Content exceeds the page; output may be clipped (scale at the 10% floor or paper fixed)."
#define LOG_GEOM_DIAG "Layout diagnostics: page %1×%2 (0.1mm), scale %3%, first-page viewBox [%4]"
#define ERR_NO_PAGES "[ERROR] The score has no renderable pages."
#define OUT_CONVERTING "Converting: %1 (%2 pages)"
#define OUT_NONE_BREAKS "  breaks=none: continuous single-system output, page sized to content (paper settings ignored)"
#define OUT_PAPER_GREW "  Auto paper: %1×%2 mm → %3×%4 mm (score too large for the original page)"
#define OUT_SCALE_REDUCED "  Auto layout scale: 100% → %1% (content exceeds the paper; layout shrunk%2)"
#define OUT_SCALE_FORCE_WARN "; [WARNING] below the warn threshold of %1%, text may be too small to read (--force allowed this, warning cannot be disabled)"
#define OUT_PAGE_SIZE "  Page size: %1 × %2 mm (images %3×%4 px @%5dpi, PDF same size)"
#define LOG_PARAMS "Parameters: DPI %1, formats %2, music font %3%4"
#define LOG_TEXT_FONT_PART ", text font: %1"
#define LOG_PAGENUM_POS "Page numbers: %1"
#define PAGENUM_BOTH "header top-right + footer centered"
#define PAGENUM_HEADER "header top-right"
#define PAGENUM_FOOTER "footer centered"
#define ERR_PAGES_ALL_OUT "[ERROR] All pages selected by --pages are out of range (valid range 1-%1)"
#define ERR_PAGES_BAD "[ERROR] Invalid --pages value: %1 (valid range 1-%2)"
#define OUT_ONLY_PAGES "  Converting page(s) %1 only (of %2 pages)"
#define LOG_REFLOW_DIAG "  [reflow diag] page %1: detected %2 ink bands, source structure has %3 systems"
#define LOG_REFLOW_ACTIVE "Line reflow: per-page equal slots (titled pages keep the header area, untitled pages start at content top, short last pages not stretched)"
#define LOG_REFLOW_SKIP "Line reflow: detected bands do not match the source structure; keeping original line spacing"
#define LOG_EMPTY_SVG "Page %1 SVG is empty."
#define LOG_PDF_PAGE_WRITTEN "PDF page %1 written (%2/%3)"
#define OUT_PDF_DONE "  Generated %1 (%2 pages, %3 KB)"
#define WARN_PDF_PARTIAL "  [WARNING] Some PDF pages failed to generate (see log)"
#define LOG_PDF_PARTIAL "PDF partial page failures: %1"
#define ERR_PDF_FAIL "  [ERROR] PDF generation failed (see log)"
#define LOG_PDF_FAIL "PDF generation failed: %1"
#define LOG_MEM_THROTTLE "Memory throttle: rasterizing one page needs about %1 MB; concurrency reduced to %2 threads"
#define LOG_PARALLEL "Parallel rasterization: %1 pages, %2 threads"
#define ERR_PAGE_FAIL "  [ERROR] Page %1 failed to generate (see log)"
#define LOG_PAGE_FAIL "Page %1 rendering failed: %2"
#define OUT_GENERATED "  Generated"
#define OUT_DONE "Done: %1"

// ---- rendering / rasterization (render.cpp, svgraster.cpp) ----
#define ERR_SVG_WRITE "failed to write svg"
#define ERR_JPG_WRITE "failed to write jpg"
#define ERR_PNG_WRITE "failed to write png"
#define ERR_NO_VALID_PAGES "no valid pages"
#define ERR_PDF_PAGE "page %1: %2"
#define ERR_PDF_CANNOT_WRITE "cannot write "
#define ERR_PDF_NEWPAGE "page %1: newPage failed"
#define ERR_SVG_EMPTY "SVG content is empty"
#define ERR_SVG_PARSE "SVG parsing failed (QtSvg)"
#define ERR_SVG_NO_SIZE "cannot determine SVG size (neither viewBox nor width/height)"
#define ERR_BITMAP_ALLOC "cannot allocate %1x%2 raster bitmap (about %3 MB); lower --dpi or --threads"
#define ERR_PAINTER_INIT "QPainter initialization failed"
#define ERR_GRAY_ALLOC "cannot allocate %1x%2 grayscale image"
#define ERR_SELFTEST "QtSvg self-test rendering failed: "
