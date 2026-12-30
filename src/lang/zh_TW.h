// mxl2jpg 语言文件: 繁體中文（台灣）
//
// 由語言動態庫編譯時選入（zh_CN.h / zh_TW.h / en_US.h / en_UK.h 之一）。
// 所有使用者可見文案（說明/錯誤/警告/日誌）都定義在這裡；程式碼註解維持簡體中文。
// 佔位符 %1/%2... 必須與 zh_CN.h / en.h(en_US/en_UK) 一一對應。
// 注意: USAGE_TEXT 中的預設值/範圍描述需與 config.h 的 CFG_* 保持同步。
#pragma once

// ---- 通用前綴 ----
#define ERR_PREFIX "[錯誤] %1"
#define WARN_PREFIX "[警告] %1"

// ---- 說明 (--help) ----
#define USAGE_TEXT \
    "mxl2jpg - MusicXML 樂譜 -> 黑白圖片/向量檔案 轉換工具\n" \
    "\n" \
    "用法:\n" \
    "  %1 <樂譜檔案...> [選項]\n" \
    "\n" \
    "支援輸入: .mxl (壓縮 MusicXML, 即 ZIP)  以及  .xml / .musicxml (未壓縮 MusicXML)\n" \
    "可一次傳入多個檔案。\n" \
    "\n" \
    "選項:\n" \
    "  -o, --output <目錄>       輸出目錄 (必填)\n" \
    "      --dpi <n>             輸出解析度 DPI (預設 300, 範圍 100~1200)\n" \
    "      --format <清單>       輸出格式, 逗號分隔: jpg / png / pdf / svg / all (預設 jpg,png)\n" \
    "                            jpg=灰階JPEG(壓縮) png=1bit黑白(無損)\n" \
    "                            pdf=黑白多頁文件  svg=向量SVG\n" \
    "      --pages <選擇>        只轉換指定頁, 如 3 / 1-4 / 1,3,5-7 (預設全部)\n" \
    "      --quality <n>         JPEG 品質 0-100 (預設 95)\n" \
    "      --threshold <n>       二值化閾值 0-255 (預設 128)\n" \
    "      --paper <規格>        版面規格: auto / a6 / a5 / a4 / a3 / a2 / a1 / a0 (預設 auto)\n" \
    "                            auto=依內容自動選 A6~A0(含橫向), 最大 A0;\n" \
    "                            指定後固定該規格(預設直向), 內容放不下時自動縮小排版\n" \
    "                            排版縮放下限 10%(不可再低); 仍放不下會裁切並警告\n" \
    "      --orientation <方向>  紙張方向: portrait|landscape (或 p|l, 預設 portrait 直向)\n" \
    "                            僅對 --paper 固定規格生效; auto 模式自動選擇方向\n" \
    "      --force               強制轉換: 自動縮排需跌破提醒閾值(預設 50%)時不再拒絕\n" \
    "                            警告必輸出且不可關閉; 閾值可在 conf/mxl2jpg.conf 的\n" \
    "                            scale-warn-threshold 修改(10~100), 縮放下限 10% 固定\n" \
    "      --page-width <n>      頁寬, 單位 0.1mm (預設: 來源檔案宣告或 A4 2100; auto 模式\n" \
    "                            放不下時自動放大到標準規格, 最大 A0; 指定後固定不變,\n" \
    "                            範圍 100~12000)\n" \
    "      --page-height <n>     頁高, 單位 0.1mm (預設: 來源檔案宣告或 A4 2970; 同上)\n" \
    "      --no-mono             保留灰階反鋸齒, 不做二值化\n" \
    "      --watermark <file>     叠加平鋪 logo 浮水印; 強制 RGB 輸出並關閉二值化\n" \
    "      --watermark-opacity <n> 浮水印不透明度 0-100 (預設 20)\n" \
    "      --watermark-scale <n>   logo 寬度佔頁寬百分比 1-100 (預設 15)\n" \
    "      --threads <n>         平行光柵化執行緒數 (預設 0 = 自動依核心數; 1 = 串行; 範圍 0~256)\n" \
"      --simd <mode>         SIMD 加速檔: auto/scalar/avx2/avx512 (預設 auto = 依 CPU\n" \
"                            自動選最高; 本機不支援時警告並自動回退)\n" \
    "      --breaks <模式>       分頁方式: auto|encoded|line|none|smart (預設依 XML)\n" \
    "                            預設: XML 有分頁標記按其分頁; 無分頁標記則不換頁(單頁)\n" \
    "                            none=不分頁不換行, 單行連續輸出, 版面依內容(頁面規格不生效)\n" \
    "      --no-reflow           不做行距重排, 保留原始行距\n" \
    "      --page-number <模式>  頁碼: none|header|footer|both (預設 none)\n" \
    "                            header=頁首右上角; footer=頁尾底部置中 (同 Word 預設版面)\n" \
    "  -h, --help                顯示說明\n" \
    "  -v, --version             顯示版本\n" \
    "\n" \
    "輸出命名: 單頁 -> <名稱>.jpg/.png/.svg ; 多頁 -> <名稱>-p01, <名稱>-p02 ... (pdf 一律單一檔案)\n" \
    "\n" \
    "設定檔: 安裝目錄 conf/ 下隨附模板 mxl2jpg.conf.default; 要改設定先複製\n" \
    "一份為 conf/mxl2jpg.conf 再改(可改介面語言/字型/上述預設參數/版面預設值/\n" \
    "資源限額/縮放提醒閾值)。字型(樂譜 music-font / 文字 text-font)需放入\n" \
    "安裝目錄 fonts/, 設定裡只寫檔名。環境變數 MXL2JPG_<鍵大寫>\n" \
    "(如 MXL2JPG_LANGUAGE / MXL2JPG_DPI)可覆蓋設定(Docker 友好)。\n" \
    "優先級: 命令列 > 環境變數 > 設定檔 > 內建預設。詳見 README。\n"

// ---- 命令列解析 (cli.cpp) ----
#define ERR_MISSING_VALUE "%1 缺少參數值"
#define ERR_NEED_INT "%1 需要整數, 收到: %2"
#define ERR_OUT_OF_RANGE "%1 超出範圍(%2~%3): %4"
#define ERR_BAD_PAPER "--paper 取值無效: %1 (支援 auto/a6/a5/a4/a3/a2/a1/a0)"
#define ERR_BAD_ORIENT "--orientation 取值無效: %1 (可選 portrait|landscape 或 p|l)"
#define ERR_BAD_BREAKS "--breaks 取值無效: %1 (支援 none/auto/line/smart/encoded)"
#define ERR_BAD_SIMD "--simd 取值無效: %1 (支援 auto/scalar/avx2/avx512)"
#define WARN_SIMD_FALLBACK "[警告] 本機 CPU/系統不支援 SIMD 指令集 %1, 已回退 %2"
#define LOG_SIMD_LEVEL "SIMD 像素核: %1 (請求 %2)"
#define ERR_BAD_PAGENUM "--page-number 取值無效: %1 (可選 none|header|footer|both)"
#define ERR_UNKNOWN_OPT "未知選項: %1"
#define ERR_BAD_FORMAT "不支援的輸出格式: %1 (可選 jpg / png / pdf / svg / all)"
#define ERR_EMPTY_FORMAT "--format 未指定任何有效格式"
#define ERR_NO_INPUT "未指定輸入樂譜檔案 (.mxl / .xml / .musicxml)"
#define ERR_NO_OUTPUT "缺少 -o/--output 輸出目錄"
#define ERR_ORIENT_NEEDS_PAPER "--orientation 僅在 --paper 指定固定規格時生效 (auto 模式自動選擇方向)"
#define PROMPT_OVERWRITE "以下輸入檔案輸出檔名(baseName)相同, 會相互覆蓋:\n%1\n是否繼續並覆蓋? (y/N): "

// ---- 設定檔 (appconf / cli.cpp) ----
#define WARN_CONF_BAD_VALUE "[警告] 設定檔 %1: 項 %2 的值無效\"%3\", 已用預設值"
#define WARN_CONF_UNKNOWN_KEY "[警告] 設定檔 %1: 未知項 %2 (已忽略)"
#define WARN_CONF_ORIENT_IGNORED "[警告] 設定檔 %1: orientation=landscape 需配合固定紙張規格(paper 目前為 auto), 已忽略"
#define WARN_ENV_BAD_VALUE "[警告] 環境變數 %1 的值無效\"%2\", 已忽略(取值要求見 conf/mxl2jpg.conf.default; 字型項只允許安裝目錄 fonts/ 內的檔名)"
#define WARN_CONF_MISSING "[警告] 環境變數 MXL2JPG_CONF 指定的設定檔 %1 不存在或無法開啟, 已改用內建預設值"
#define ERR_FONT_PATH_ILLEGAL "[錯誤] 字型設定只接受檔名(不含路徑): 項 %1 的值 \"%2\" 含路徑; 字型檔必須放在程式安裝目錄 fonts/ 下, 請只寫檔名(如 Bravura.otf、NotoSansCJKsc-Regular.otf)"

// ---- 進入點 (main.cpp) ----
#define ERR_RASTER_UNAVAILABLE "[錯誤] 圖片產生元件無法使用, 請確認程式檔案完整 (詳見日誌)"
#define LOG_QTSVG_INIT_FAIL "QtSvg 初始化失敗: %1"
#define LOG_CPP_EXCEPTION "C++ 例外: %1"
#define LOG_CPP_EXCEPTION_UNKNOWN "未處理的 C++ 例外"
#define LOG_DLL_MISSING "找不到動態連結程式庫(DLL), 已靜默返回"
#define LOG_SEH_EXCEPTION "未處理的例外 (0x%1)"

// ---- 轉換主流程 (convert.cpp) ----
#define ERR_FILE_NOT_FOUND "[錯誤] 檔案不存在: %1"
#define LOG_NO_DATA_DIR "找不到 Verovio 資源目錄(data/fonts)。請放置 data 目錄或設定 VEROVIO_DATA。"
#define LOG_BRAVURA_REG_FAIL "Bravura.otf/Leipzig 註冊失敗, 回退到 data 內字型。"
#define LOG_RESOURCE_PATH_FAIL "SetResourcePath 傳回 false (資源路徑: %1)"
#define LOG_MUSIC_FONT_MISSING "樂譜字型缺失: data 目錄無 Bravura.woff2。"
#define LOG_MUSIC_FONT_CORRUPT "樂譜字型損壞: data/fonts/Bravura.woff2 存在但無法解析(檔案損壞或不完整)。"
#define LOG_MUSIC_FONT_UNAVAILABLE "樂譜字型無法使用(Bravura.otf 與 data 內 Bravura.woff2 缺失或損壞), 無法繪製樂譜符號, 已報錯返回。"
#define ERR_MUSIC_FONT_UNAVAILABLE "[錯誤] 樂譜字型無法使用(Bravura.otf 與 data 內 Bravura.woff2 缺失或損壞), 無法繪製樂譜符號"
#define WARN_CONF_MUSIC_FONT_BAD "[警告] 設定的樂譜字型 %1 不是有效的字型檔案(無法解析), 已回退預設樂譜字型"
#define LOG_CJK_REG_FAIL "中文字型註冊失敗: %1"
#define WARN_CONF_TEXT_FONT_BAD "[警告] 設定的文字字型 %1 不是有效的字型檔案(無法解析), 已忽略該字型"
#define WARN_TEXT_FONT_MISSING "[警告] 文字字型無法使用(找不到隨附 Noto Sans CJK SC), 樂譜中的歌詞/標題/文字標註等無法正確列印到圖片"
#define PROMPT_NO_TEXT_FONT "文字無法正確輸出到圖片, 是否繼續? (y/N): "
#define LOG_TEXT_FONT_UNAVAILABLE "文字字型無法使用(找不到隨附 Noto Sans CJK SC, 且 conf text-font/環境變數未指定有效字型)。"
#define WARN_XML_TRUNCATED "[警告] 輸入樂譜 XML 可能被截斷(解析提前結束: %1), 可能只渲染已讀取的前半部分, 結果不完整。"
#define LOG_OPTIONS_FAIL "套用 Verovio 選項失敗, 使用預設值繼續。"
#define LOG_MXL_EXTRACT_FAIL ".mxl 根文件擷取失敗, 回退 Verovio 內建解壓縮(來源版面/分頁標記無法使用)。"
#define ERR_LOAD_FAIL "[錯誤] 無法讀取樂譜: %1 (詳見日誌)"
#define LOG_LOAD_FAIL "載入樂譜失敗: %1\nVerovio 日誌: %2"
#define LOG_ENCODED_BREAKS "偵測到來源檔案明確分頁標記, 依來源檔案分頁排版"
#define PAPER_LANDSCAPE_SUFFIX "橫"
#define LOG_PAPER_FIXED "版面固定: %1 (%2×%3 mm)"
#define LOG_PAPER_AUTO_INIT "版面自適應: 初始規格 %1 (%2×%3 mm)"
#define LOG_NONE_BREAKS_GEOM "breaks=none: 單行連續輸出, 版面依內容 %1×%2 mm (--paper/--page-* 不生效)"
#define LOG_AUTO_GROW "版面自適應 第%1輪: 放大到 %2 (%3×%4 mm)"
#define LOG_SCALE_FLOOR "版面自適應: 排版縮放已達下限 10% (不能再低), 內容仍可能放不下, 維持現狀"
#define ERR_TOO_SMALL "[錯誤] 內容超出%1, 需將排版縮小到 %2% (低於提醒閾值 %3%, 譜面字體過小無法看清), 已拒絕轉換。請改用更大版面(如 --paper a3/a2/a1/a0 或 auto, 或 --orientation landscape 橫向); 或加 --force 允許繼續縮放(警告不可關閉; 閾值可在安裝目錄 conf/mxl2jpg.conf 的 scale-warn-threshold 修改, 縮放下限 10% 固定)。"
#define PAPER_CHOSEN "所選版面"
#define PAPER_MAX_A0 "最大規格(A0)"
#define LOG_FORCE_SCALE_WARN "[警告] 排版已縮小到 %1% (低於提醒閾值 %2%), 字體過小可能無法看清 (--force 已放行; 警告不可關閉)"
#define LOG_AUTO_SHRINK "版面自適應 第%1輪: %2 放不下, 排版縮小到 %3%"
#define WARN_SINGLE_PAGE_EXTEND "[警告] 內容過大: 已按最小縮放 %1% 將頁面加高到 %2 mm 以單頁承接全部內容(XML 無分頁標記, 不換頁; 超出標準規格 A0)。"
#define WARN_CLIPPED "[警告] 內容超出所選頁面, 輸出可能被裁切 (縮放已達下限 10% 或版面已固定)。"
#define LOG_GEOM_DIAG "版面診斷: 頁面 %1×%2 (0.1mm), scale %3%, 首頁 viewBox [%4]"
#define ERR_NO_PAGES "[錯誤] 樂譜沒有可渲染的頁面。"
#define OUT_CONVERTING "正在轉換: %1 (共 %2 頁)"
#define OUT_NONE_BREAKS "  breaks=none: 單行連續輸出, 版面依內容 (頁面規格設定不生效)"
#define OUT_PAPER_GREW "  版面自適應: %1×%2 mm → %3×%4 mm (樂譜較大, 原頁面放不下)"
#define OUT_SCALE_REDUCED "  排版自動縮放: 100% → %1% (內容超出所選版面, 已縮小排版%2)"
#define OUT_SCALE_FORCE_WARN "; [警告] 低於提醒閾值 %1%, 字體過小可能無法看清 (--force 已放行, 警告不可關閉)"
#define OUT_PAGE_SIZE "  頁面尺寸: %1 × %2 mm (圖片 %3×%4 px @%5dpi, PDF 同尺寸)"
#define LOG_PARAMS "轉換參數: DPI %1, 格式 %2, 樂譜字型 %3%4"
#define LOG_TEXT_FONT_PART ", 文字字型: %1"
#define LOG_PAGENUM_POS "頁碼位置: %1"
#define PAGENUM_BOTH "頁首右上 + 頁尾置中"
#define PAGENUM_HEADER "頁首右上"
#define PAGENUM_FOOTER "頁尾置中"
#define ERR_PAGES_ALL_OUT "[錯誤] --pages 選擇的頁全部超出範圍 (有效範圍 1-%1)"
#define ERR_PAGES_BAD "[錯誤] --pages 參數無效: %1 (有效範圍 1-%2)"
#define OUT_ONLY_PAGES "  僅轉換第 %1 頁 (共 %2 頁)"
#define LOG_REFLOW_DIAG "  [重排診斷] 第 %1 頁: 偵測行帶 %2 條, 來源結構 %3 行"
#define LOG_REFLOW_ACTIVE "行距重排: 逐頁行槽鋪頁 (有標題頁保留頁首, 無標題頁從內容頂端起排, 殘頁不拉伸)"
#define LOG_REFLOW_SKIP "行距重排: 行帶偵測與來源結構不一致, 保留原始行距"
#define LOG_EMPTY_SVG "第 %1 頁 SVG 為空。"
#define LOG_PDF_PAGE_WRITTEN "PDF 第 %1 頁已寫入 (%2/%3)"
#define OUT_PDF_DONE "  已產生 %1 (%2 頁, %3 KB)"
#define WARN_PDF_PARTIAL "  [警告] PDF 部分頁面產生失敗 (詳見日誌)"
#define LOG_PDF_PARTIAL "PDF 部分頁面失敗: %1"
#define ERR_PDF_FAIL "  [錯誤] PDF 產生失敗 (詳見日誌)"
#define LOG_PDF_FAIL "PDF 產生失敗: %1"
#define LOG_MEM_THROTTLE "記憶體限流: 單頁光柵化約需 %1 MB, 並行降到 %2 個執行緒"
#define LOG_PARALLEL "平行光柵化: %1 頁, %2 個執行緒"
#define ERR_PAGE_FAIL "  [錯誤] 第 %1 頁產生失敗 (詳見日誌)"
#define LOG_PAGE_FAIL "第 %1 頁渲染失敗: %2"
#define OUT_GENERATED "  已產生"
#define OUT_DONE "完成: %1"

// ---- 渲染/光柵化 (render.cpp, svgraster.cpp) ----
#define ERR_SVG_WRITE "svg 寫入失敗"
#define ERR_JPG_WRITE "jpg 寫入失敗"
#define ERR_PNG_WRITE "png 寫入失敗"
#define ERR_NO_VALID_PAGES "無有效頁面"
#define ERR_PDF_PAGE "第 %1 頁: %2"
#define ERR_PDF_CANNOT_WRITE "無法寫入 "
#define ERR_PDF_NEWPAGE "第 %1 頁: newPage 失敗"
#define ERR_SVG_EMPTY "SVG 內容為空"
#define ERR_SVG_PARSE "SVG 解析失敗(QtSvg)"
#define ERR_SVG_NO_SIZE "無法判定 SVG 尺寸(既無 viewBox 也無 width/height)"
#define ERR_BITMAP_ALLOC "無法配置 %1x%2 光柵點陣圖(約 %3 MB), 請降低 --dpi 或 --threads"
#define ERR_PAINTER_INIT "QPainter 初始化失敗"
#define ERR_GRAY_ALLOC "無法配置 %1x%2 灰階圖"
#define ERR_SELFTEST "QtSvg 自我測試渲染失敗: "
#define ERR_WATERMARK_LOAD "[錯誤] 無法載入浮水印圖片: %1"
#define LOG_WATERMARK "浮水印: %1 (不透明度 %2%, 寬度佔頁寬 %3%)"
