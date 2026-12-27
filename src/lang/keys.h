// mxl2jpg 语言键表 —— 唯一键清单 (zh_CN.h / zh_TW.h / en_US.h 必须逐键对应)
//
// X(宏名) 列表同时驱动:
//   * lang/lang.def          Windows 导出符号表(由 tools/gen-lang-tables.py 生成)
//   * lang 库的表长校验       MXL_LANG_KEY_COUNT
//   * exe 内置兜底表          src/lang_builtin.h (简体中文, 生成物, 勿手改)
//
// 新增文案: 在此加一行 X(KEY), 并在三个语言文件里各加同名 #define,
// 然后重跑 tools/gen-lang-tables.py 重新生成 lang.def 与 lang_builtin.h。
#pragma once

#define MXL_LANG_KEYS(X) \
    X(ERR_PREFIX) \
    X(WARN_PREFIX) \
    X(USAGE_TEXT) \
    X(ERR_MISSING_VALUE) \
    X(ERR_NEED_INT) \
    X(ERR_OUT_OF_RANGE) \
    X(ERR_BAD_PAPER) \
    X(ERR_BAD_ORIENT) \
    X(ERR_BAD_BREAKS) \
    X(ERR_BAD_PAGENUM) \
    X(ERR_UNKNOWN_OPT) \
    X(ERR_BAD_FORMAT) \
    X(ERR_EMPTY_FORMAT) \
    X(ERR_NO_INPUT) \
    X(ERR_NO_OUTPUT) \
    X(ERR_ORIENT_NEEDS_PAPER) \
    X(ERR_RASTER_UNAVAILABLE) \
    X(LOG_QTSVG_INIT_FAIL) \
    X(LOG_CPP_EXCEPTION) \
    X(LOG_CPP_EXCEPTION_UNKNOWN) \
    X(LOG_DLL_MISSING) \
    X(LOG_SEH_EXCEPTION) \
    X(ERR_FILE_NOT_FOUND) \
    X(LOG_NO_DATA_DIR) \
    X(LOG_BRAVURA_REG_FAIL) \
    X(LOG_RESOURCE_PATH_FAIL) \
    X(LOG_MUSIC_FONT_MISSING) \
    X(LOG_MUSIC_FONT_UNAVAILABLE) \
    X(LOG_CJK_REG_FAIL) \
    X(ERR_TEXT_FONT_UNAVAILABLE) \
    X(LOG_TEXT_FONT_UNAVAILABLE) \
    X(LOG_OPTIONS_FAIL) \
    X(LOG_MXL_EXTRACT_FAIL) \
    X(ERR_LOAD_FAIL) \
    X(LOG_LOAD_FAIL) \
    X(LOG_ENCODED_BREAKS) \
    X(PAPER_LANDSCAPE_SUFFIX) \
    X(LOG_PAPER_FIXED) \
    X(LOG_PAPER_AUTO_INIT) \
    X(LOG_NONE_BREAKS_GEOM) \
    X(LOG_AUTO_GROW) \
    X(LOG_SCALE_FLOOR) \
    X(ERR_TOO_SMALL) \
    X(PAPER_CHOSEN) \
    X(PAPER_MAX_A0) \
    X(LOG_FORCE_SCALE_WARN) \
    X(LOG_AUTO_SHRINK) \
    X(WARN_SINGLE_PAGE_EXTEND) \
    X(WARN_CLIPPED) \
    X(LOG_GEOM_DIAG) \
    X(ERR_NO_PAGES) \
    X(OUT_CONVERTING) \
    X(OUT_NONE_BREAKS) \
    X(OUT_PAPER_GREW) \
    X(OUT_SCALE_REDUCED) \
    X(OUT_SCALE_FORCE_WARN) \
    X(OUT_PAGE_SIZE) \
    X(LOG_PARAMS) \
    X(LOG_TEXT_FONT_PART) \
    X(LOG_PAGENUM_POS) \
    X(PAGENUM_BOTH) \
    X(PAGENUM_HEADER) \
    X(PAGENUM_FOOTER) \
    X(ERR_PAGES_ALL_OUT) \
    X(ERR_PAGES_BAD) \
    X(OUT_ONLY_PAGES) \
    X(LOG_REFLOW_DIAG) \
    X(LOG_REFLOW_ACTIVE) \
    X(LOG_REFLOW_SKIP) \
    X(LOG_EMPTY_SVG) \
    X(LOG_PDF_PAGE_WRITTEN) \
    X(OUT_PDF_DONE) \
    X(WARN_PDF_PARTIAL) \
    X(LOG_PDF_PARTIAL) \
    X(ERR_PDF_FAIL) \
    X(LOG_PDF_FAIL) \
    X(LOG_MEM_THROTTLE) \
    X(LOG_PARALLEL) \
    X(ERR_PAGE_FAIL) \
    X(LOG_PAGE_FAIL) \
    X(OUT_GENERATED) \
    X(OUT_DONE) \
    X(ERR_SVG_WRITE) \
    X(ERR_JPG_WRITE) \
    X(ERR_PNG_WRITE) \
    X(ERR_NO_VALID_PAGES) \
    X(ERR_PDF_PAGE) \
    X(ERR_PDF_CANNOT_WRITE) \
    X(ERR_PDF_NEWPAGE) \
    X(ERR_SVG_EMPTY) \
    X(ERR_SVG_PARSE) \
    X(ERR_SVG_NO_SIZE) \
    X(ERR_BITMAP_ALLOC) \
    X(ERR_PAINTER_INIT) \
    X(ERR_GRAY_ALLOC) \
    X(ERR_SELFTEST)

// 键总数 (X-macro 计数)
#define MXL_LANG_COUNT_ONE(key) +1
#define MXL_LANG_KEY_COUNT (0 MXL_LANG_KEYS(MXL_LANG_COUNT_ONE))
