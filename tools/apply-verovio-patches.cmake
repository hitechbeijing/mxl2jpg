# ============================================================================
# apply-verovio-patches.cmake -- 把 mxl2jpg/patches/*.patch 应用到 Verovio 源码树
#
# 纯 CMake 脚本实现, Windows / macOS / Linux 通用, 不依赖 git / patch / python /
# PowerShell 等任何额外工具 (CMake 本就是本项目的必装依赖)。
#
# 设计: mxl2jpg 根据自身输出与展示需求对 Verovio 做本地定制, 项目改动全部以
#       补丁形式存放在 mxl2jpg/patches/。构建前幂等应用:
#         * 补丁可应用         -> 应用(按内容精确定位, 允许行号偏移)
#         * 补丁已应用         -> 跳过
#         * 两者都不成立       -> 报错(上游代码已变, 需人工 rebase 补丁)
#       mxl2jpg 的 CMake configure 默认自动执行本脚本
#       (开关: -DMXL2JPG_APPLY_VEROVIO_PATCHES=OFF)。
#
# 手动用法(任意平台):
#   cmake -DVEROVIO_ROOT=<verovio源码目录> [-DREVERSE=ON] -P apply-verovio-patches.cmake
#   REVERSE=ON 把已应用的补丁撤掉(恢复上游原样), 便于升级对照/重做。
#
# 实现说明: 全程用 string(FIND/SUBSTRING) 在整段文本上做精确块匹配与替换,
#   不把文件内容拆成 CMake 列表(避免源码中 ';' 与 '\' 的列表转义问题);
#   每个 hunk 要求旧文本块在目标文件中唯一出现, 否则报错而不是猜位置。
#   保留原文件的换行风格(CRLF/LF)与结尾换行。
#   补丁格式兼容: git diff / git format-patch(邮件头自动跳过) / 普通 diff -u;
#   编码容错: 自动去 UTF-8 BOM; 误存为 UTF-16 的纯 ASCII 补丁去 NUL 救回(并警告)。
# ============================================================================

# 脚本模式(cmake -P)不会自动设置策略, 必须显式声明本脚本依赖的行为:
# * CMP0012 NEW: if()/while() 识别 TRUE/FALSE 布尔常量。OLD 行为下 while(TRUE)
#   会把 TRUE 当未定义变量 => 条件恒假, 逐行解析循环一次都不执行(曾导致
#   "no diff sections parsed")。
# * CMP0130 NEW (CMake >= 3.31): while() 条件求值错误显式诊断, 避免 dev 警告。
# (老版本 CMake 无 CMP0130, if(POLICY) 保护跳过)
if(POLICY CMP0012)
    cmake_policy(SET CMP0012 NEW)
endif()
# CMP0053 NEW: 变量展开结果中的反斜杠不再二次求值 —— 补丁/源码文本里的 "\n" 等
# 字面量必须原样保留, OLD 规则会破坏含转义序列的 C++ 代码块匹配。
if(POLICY CMP0053)
    cmake_policy(SET CMP0053 NEW)
endif()
# CMP0054 NEW: if() 中带引号的参数不再被当变量解引用(本脚本引号参数均为字面量)。
if(POLICY CMP0054)
    cmake_policy(SET CMP0054 NEW)
endif()
if(POLICY CMP0130)
    cmake_policy(SET CMP0130 NEW)
endif()

if(NOT DEFINED PATCH_DIR)
    set(PATCH_DIR "${CMAKE_CURRENT_LIST_DIR}/../patches")
endif()
if(NOT DEFINED VEROVIO_ROOT)
    set(VEROVIO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../verovio-version-6.5.0")
endif()
if(NOT DEFINED REVERSE)
    set(REVERSE OFF)
endif()
get_filename_component(VEROVIO_ROOT "${VEROVIO_ROOT}" ABSOLUTE)
get_filename_component(PATCH_DIR "${PATCH_DIR}" ABSOLUTE)

if(NOT EXISTS "${VEROVIO_ROOT}/src")
    message(FATAL_ERROR "Verovio source not found: ${VEROVIO_ROOT}")
endif()
file(GLOB _patches "${PATCH_DIR}/*.patch")
if(NOT _patches)
    message(STATUS "verovio patches: none in ${PATCH_DIR}")
    return()
endif()
list(SORT _patches)
if(REVERSE)
    list(REVERSE _patches)
endif()

set(_applied 0)
set(_skipped 0)
set(_plan_n 0)          # 两遍处理: 先全部算好再统一写盘, 避免多文件补丁留下中间态
set(_total 0)

foreach(_p IN LISTS _patches)
    get_filename_component(_pname "${_p}" NAME)
    math(EXPR _total "${_total}+1")

    # ---- 读取补丁并规范化换行 ----
    file(READ "${_p}" _raw)
    string(REPLACE "\r\n" "\n" _raw "${_raw}")

    # ---- 编码容错 ----
    # UTF-8 BOM: 必须去掉, 否则首行 "diff --git" 不在 0 位, 整个补丁解析不出文件段
    string(ASCII 239 187 191 _bom)
    string(FIND "${_raw}" "${_bom}" _bomp)
    if(_bomp EQUAL 0)
        string(SUBSTRING "${_raw}" 3 -1 _raw)
        message(WARNING "${_pname}: stripped UTF-8 BOM (please re-save without BOM)")
    endif()
    # NUL 字节: 多半是误存成 UTF-16(如 PowerShell '>' 重定向)。补丁应为 ASCII/UTF-8;
    # 纯 ASCII/UTF-8 内容去掉 NUL 即可救回 UTF-16LE/BE, 含中文的 UTF-16 救不回会在后续匹配时报错。
    # (CMake 的 string(ASCII 0) 非法, 无法直接构造 NUL 搜索串, 故用 HEX 读取逐字节检测)
    file(READ "${_p}" _hex HEX)
    string(REGEX MATCHALL ".." _bytes "${_hex}")
    list(FIND _bytes "00" _nulp)
    if(_nulp GREATER -1)
        list(REMOVE_ITEM _bytes "00")
        if(NOT _bytes)
            message(FATAL_ERROR "${_pname}: patch file contains only NUL bytes")
        endif()
        set(_codes "")
        foreach(_b IN LISTS _bytes)
            math(EXPR _d "0x${_b}")
            list(APPEND _codes ${_d})
        endforeach()
        string(ASCII ${_codes} _raw)
        string(REPLACE "\r\n" "\n" _raw "${_raw}")
        message(WARNING "${_pname}: stripped NUL bytes (file looks like UTF-16; please re-save as UTF-8)")
    endif()
    string(LENGTH "${_raw}" _rawlen0)
    if(_rawlen0 EQUAL 0)
        message(FATAL_ERROR "${_pname}: patch file is empty")
    endif()

    string(LENGTH "${_raw}" _len)
    string(FIND "${_raw}" "\n" _lastnl REVERSE)
    math(EXPR _lastidx "${_len}-1")
    if(_lastnl EQUAL _lastidx)
        string(SUBSTRING "${_raw}" 0 ${_lastidx} _raw)   # 去掉结尾换行, 便于逐行循环
    endif()

    # ---- 解析 unified diff (逐行, 不拆列表) ----
    # 产出: _nsec 个文件段; _sec_path_<i>; _sec_nh_<i> 个 hunk;
    #       _h_old_<i>_<j> / _h_new_<i>_<j> (以 \n 连接的文本块)
    set(_in_diff FALSE)
    set(_nsec 0)
    set(_cur -1)
    set(_hidx -1)
    set(_rest "${_raw}")
    while(TRUE)
        string(FIND "${_rest}" "\n" _nl)
        if(_nl EQUAL -1)
            set(_ln "${_rest}")
            set(_last TRUE)
        else()
            string(SUBSTRING "${_rest}" 0 ${_nl} _ln)
            math(EXPR _s "${_nl}+1")
            string(SUBSTRING "${_rest}" ${_s} -1 _rest)
            set(_last FALSE)
        endif()

        string(LENGTH "${_ln}" _lnlen)
        string(FIND "${_ln}" "diff --git " _dp)
        string(FIND "${_ln}" "--- " _tm)
        string(FIND "${_ln}" "+++ " _tp)
        if(_dp EQUAL 0)
            set(_in_diff TRUE)
            set(_cur -1)
            set(_hidx -1)
        elseif(_tm EQUAL 0 AND _hidx EQUAL -1)
            # --- 文件头: 兼容无 "diff --git" 行的普通 diff -u 补丁。
            # 限定 _hidx=-1(hunk 之外), 避免把 hunk 正文里以 "-- " 开头的删除行误判为头
            set(_in_diff TRUE)
        elseif(_in_diff)
            string(FIND "${_ln}" "@@ " _th)
            if(_tp EQUAL 0 AND _hidx EQUAL -1)
                string(SUBSTRING "${_ln}" 4 -1 _path)
                string(STRIP "${_path}" _path)
                string(FIND "${_path}" "b/" _bp)
                if(_bp EQUAL 0)
                    string(SUBSTRING "${_path}" 2 -1 _path)
                endif()
                set(_cur ${_nsec})
                set(_sec_path_${_cur} "${_path}")
                set(_sec_nh_${_cur} 0)
                math(EXPR _nsec "${_nsec}+1")
                set(_hidx -1)
            elseif(_th EQUAL 0)
                if(NOT _ln MATCHES "^@@ -([0-9]+)(,([0-9]+))? \\+([0-9]+)(,([0-9]+))? @@")
                    message(FATAL_ERROR "${_pname}: bad hunk header: ${_ln}")
                endif()
                set(_hidx ${_sec_nh_${_cur}})
                set(_h_old_${_cur}_${_hidx} "")
                set(_h_new_${_cur}_${_hidx} "")
                set(_h_oldn_${_cur}_${_hidx} 0)
                set(_h_newn_${_cur}_${_hidx} 0)
                # 期望行数(省略时默认 1): 行数满足后关闭 hunk,
                # 避免把后续文件段的 ---/+++ 头误当作 hunk 正文
                if(CMAKE_MATCH_3 STREQUAL "")
                    set(_h_oldexp_${_cur}_${_hidx} 1)
                else()
                    set(_h_oldexp_${_cur}_${_hidx} ${CMAKE_MATCH_3})
                endif()
                if(CMAKE_MATCH_6 STREQUAL "")
                    set(_h_newexp_${_cur}_${_hidx} 1)
                else()
                    set(_h_newexp_${_cur}_${_hidx} ${CMAKE_MATCH_6})
                endif()
                math(EXPR _sec_nh_${_cur} "${_sec_nh_${_cur}}+1")
            elseif(_hidx GREATER -1)
                string(FIND "${_ln}" "\\" _bs)
                if(_bs EQUAL 0)
                    # "\ No newline at end of file" 标记: 跳过
                else()
                    if(_lnlen EQUAL 0)
                        set(_tag " ")
                        set(_body "")
                    else()
                        string(SUBSTRING "${_ln}" 0 1 _tag)
                        string(SUBSTRING "${_ln}" 1 -1 _body)
                    endif()
                    if(_tag STREQUAL " " OR _tag STREQUAL "-")
                        if(_h_oldn_${_cur}_${_hidx} EQUAL 0)
                            set(_h_old_${_cur}_${_hidx} "${_body}")
                        else()
                            set(_h_old_${_cur}_${_hidx} "${_h_old_${_cur}_${_hidx}}\n${_body}")
                        endif()
                        math(EXPR _h_oldn_${_cur}_${_hidx} "${_h_oldn_${_cur}_${_hidx}}+1")
                    endif()
                    if(_tag STREQUAL " " OR _tag STREQUAL "+")
                        if(_h_newn_${_cur}_${_hidx} EQUAL 0)
                            set(_h_new_${_cur}_${_hidx} "${_body}")
                        else()
                            set(_h_new_${_cur}_${_hidx} "${_h_new_${_cur}_${_hidx}}\n${_body}")
                        endif()
                        math(EXPR _h_newn_${_cur}_${_hidx} "${_h_newn_${_cur}_${_hidx}}+1")
                    endif()
                    if(NOT _tag STREQUAL " " AND NOT _tag STREQUAL "-" AND NOT _tag STREQUAL "+")
                        set(_hidx -1)   # 未知行: 结束当前 hunk
                    endif()
                    # hunk 行数已满足 -> 关闭, 后续 ---/+++ 视为新文件段头
                    if(_hidx GREATER -1)
                        if(_h_oldn_${_cur}_${_hidx} GREATER_EQUAL _h_oldexp_${_cur}_${_hidx} AND
                            _h_newn_${_cur}_${_hidx} GREATER_EQUAL _h_newexp_${_cur}_${_hidx})
                            set(_hidx -1)
                        endif()
                    endif()
                endif()
            endif()
        endif()

        if(_last)
            break()
        endif()
    endwhile()

    if(_nsec EQUAL 0)
        string(SUBSTRING "${_raw}" 0 80 _head)
        message(FATAL_ERROR "${_pname}: no diff sections parsed "
            "(expected unified diff in UTF-8/ASCII; first chars: [${_head}])")
    endif()

    # ---- 逐文件段计算结果(先不写盘) ----
    set(_file_changed_any FALSE)
    math(EXPR _seclast "${_nsec}-1")
    foreach(_i RANGE ${_seclast})
        set(_target "${VEROVIO_ROOT}/${_sec_path_${_i}}")
        if(NOT EXISTS "${_target}")
            message(FATAL_ERROR "${_pname}: target file missing: ${_sec_path_${_i}}")
        endif()
        file(READ "${_target}" _text)
        string(FIND "${_text}" "\r\n" _cr)
        if(_cr GREATER -1)
            set(_eol "\r\n")
        else()
            set(_eol "\n")
        endif()
        string(REPLACE "\r\n" "\n" _text "${_text}")
        string(LENGTH "${_text}" _tlen)
        string(FIND "${_text}" "\n" _tlast REVERSE)
        math(EXPR _tlastidx "${_tlen}-1")
        if(_tlast EQUAL _tlastidx)
            set(_trail TRUE)
        else()
            set(_trail FALSE)
        endif()

        set(_file_changed FALSE)
        math(EXPR _hlast "${_sec_nh_${_i}}-1")
        foreach(_j RANGE ${_hlast})
            if(REVERSE)
                set(_old "${_h_new_${_i}_${_j}}")
                set(_new "${_h_old_${_i}_${_j}}")
                set(_oldn ${_h_newn_${_i}_${_j}})
            else()
                set(_old "${_h_old_${_i}_${_j}}")
                set(_new "${_h_new_${_i}_${_j}}")
                set(_oldn ${_h_oldn_${_i}_${_j}})
            endif()
            if(_oldn EQUAL 0)
                message(FATAL_ERROR "${_pname}: pure-insertion hunk (no context) is not supported")
            endif()
            string(FIND "${_text}" "${_old}" _idx)
            if(_idx GREATER -1)
                # 唯一性检查: 旧块必须只出现一次, 否则拒绝猜位置
                math(EXPR _a "${_idx}+1")
                string(SUBSTRING "${_text}" ${_a} -1 _tail)
                string(FIND "${_tail}" "${_old}" _idx2)
                if(_idx2 GREATER -1)
                    message(FATAL_ERROR "${_pname} (${_sec_path_${_i}}): hunk context is ambiguous (matches more than once)")
                endif()
                string(LENGTH "${_old}" _olen)
                string(SUBSTRING "${_text}" 0 ${_idx} _before)
                math(EXPR _e "${_idx}+${_olen}")
                string(SUBSTRING "${_text}" ${_e} -1 _after)
                set(_text "${_before}${_new}${_after}")
                set(_file_changed TRUE)
            else()
                string(FIND "${_text}" "${_new}" _idxn)
                if(_idxn EQUAL -1)
                    message(FATAL_ERROR
                        "${_pname} (${_sec_path_${_i}}): patch neither applies nor is already in place. "
                        "Upstream code changed? Rebase the patch onto the new source.")
                endif()
                # 该 hunk 已处于目标状态: 跳过
            endif()
        endforeach()

        if(_file_changed)
            # 保持结尾换行习惯
            string(LENGTH "${_text}" _tlen2)
            string(FIND "${_text}" "\n" _tlast2 REVERSE)
            math(EXPR _tlastidx2 "${_tlen2}-1")
            if(_trail AND NOT _tlast2 EQUAL _tlastidx2)
                string(APPEND _text "\n")
            elseif(NOT _trail AND _tlast2 EQUAL _tlastidx2)
                string(SUBSTRING "${_text}" 0 ${_tlastidx2} _text)
            endif()
            string(REPLACE "\n" "${_eol}" _text "${_text}")
            set(_plan_path_${_plan_n} "${_target}")
            set(_plan_text_${_plan_n} "${_text}")
            math(EXPR _plan_n "${_plan_n}+1")
            set(_file_changed_any TRUE)
        endif()
    endforeach()

    if(_file_changed_any)
        if(REVERSE)
            message(STATUS "  reversed ${_pname}")
        else()
            message(STATUS "  applied  ${_pname}")
        endif()
        math(EXPR _applied "${_applied}+1")
    else()
        message(STATUS "  already  ${_pname}")
        math(EXPR _skipped "${_skipped}+1")
    endif()
endforeach()

# ---- 统一写盘 ----
if(_plan_n GREATER 0)
    math(EXPR _planlast "${_plan_n}-1")
    foreach(_k RANGE ${_planlast})
        file(WRITE "${_plan_path_${_k}}" "${_plan_text_${_k}}")
    endforeach()
endif()

if(REVERSE)
    message(STATUS "verovio patches: ${_applied} reversed, ${_skipped} already in place (${_total} total)")
else()
    message(STATUS "verovio patches: ${_applied} applied, ${_skipped} already in place (${_total} total)")
endif()
