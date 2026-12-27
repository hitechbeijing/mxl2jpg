#!/bin/sh
# ============================================================================
# mxl2jpg 容器入口: 设好无头渲染环境后转发到 /opt/mxl2jpg/mxl2jpg。
# 环境变量可被 docker run -e 覆盖 (QT_QPA_PLATFORM / LD_LIBRARY_PATH)。
# 换语言: -v /path/libmxl2jpg_lang.so:/opt/mxl2jpg/libmxl2jpg_lang.so:ro
#         (镜像内 /opt/mxl2jpg/lang/{zh_CN,zh_TW,en_US}/ 备有三种)
# ============================================================================
export QT_QPA_PLATFORM="${QT_QPA_PLATFORM:-offscreen}"
export LD_LIBRARY_PATH="/opt/mxl2jpg${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
exec /opt/mxl2jpg/mxl2jpg "$@"
