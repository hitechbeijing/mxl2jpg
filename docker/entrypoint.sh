#!/bin/sh
# ============================================================================
# mxl2jpg 容器入口: 设好无头渲染环境后转发到 /opt/mxl2jpg/mxl2jpg。
#
# 配置(环境变量, docker run -e 即可, 优先于用户配置文件):
#   MXL2JPG_LANGUAGE=zh_CN|zh_TW|en_US|en_UK|auto   界面语言(单语言库含四种语言, 随包 lang/)
#   MXL2JPG_DPI / MXL2JPG_QUALITY / MXL2JPG_THRESHOLD / MXL2JPG_FORMAT
#   MXL2JPG_THREADS / MXL2JPG_THREADS_CAP / MXL2JPG_RASTER_MEM_BUDGET_MB
#   MXL2JPG_SCALE_WARN_THRESHOLD              缩放提醒阈值(10~100, 默认 50)
#   MXL2JPG_PAPER / MXL2JPG_PAGE_WIDTH / MXL2JPG_PAGE_HEIGHT / MXL2JPG_MARGIN ...
#   键名规则: MXL2JPG_<配置键大写, '-' 换 '_'>;
#   完整键清单见镜像内模板 /opt/mxl2jpg/conf/mxl2jpg.conf.default。
#   字体: MXL2JPG_TEXT_FONT / MXL2JPG_MUSIC_FONT 只允许字体文件名,
#         字体文件需挂载到 /opt/mxl2jpg/fonts/ 下。
#   也可整份挂载用户配置(从模板复制一份改好):
#     -v /path/mxl2jpg.conf:/opt/mxl2jpg/conf/mxl2jpg.conf:ro
# 其它环境变量可被 docker run -e 覆盖 (QT_QPA_PLATFORM / LD_LIBRARY_PATH)。
# ============================================================================
export QT_QPA_PLATFORM="${QT_QPA_PLATFORM:-offscreen}"
export LD_LIBRARY_PATH="/opt/mxl2jpg${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
exec /opt/mxl2jpg/mxl2jpg "$@"