/**
 * @file    cfg.h
 * @brief   系统设置（需求 G-2/G-3）：运行参数设置、数据备份与恢复。
 * @author  [姓名]
 * @date    2026-12-04
 * @version 1.0.0
 * @note    本文件由原 biz/sysconf.c 改名而来，两个理由：
 *          1) sysconf 是 POSIX <unistd.h> 的标准函数名（long sysconf(int)），
 *             占用外部命名空间，将来任何文件包含 unistd.h 都有撞名风险；
 *          2) config / conf / sysconf 三套写法指同一概念，属一义多名。
 *          定案：编译期常量归 common/config.h，运行期参数归本模块 cfg_。
 *          注意：需求 G-1「用户管理」不在本模块，已单列 biz/user.h。
 */

#ifndef WMS_CFG_H
#define WMS_CFG_H

#include "../common/types.h"
#include "../common/error_code.h"
#include "../common/config.h"

/*
 * 命名约定
 *   模块前缀  cfg_           对应需求 G-2、G-3
 *   类型      CfgItem      运行时参数项（键、值、默认值、说明）
 *   枚举值    CFG_ + 参数项名
 *   权限宏    PERM_CFG_UPDATE
 *   取消      sysconf_xxx / conf_xxx / config_xxx（与 common/config.h 撞概念）
 *
 * 待登记函数
 *   cfg_load      读参数表；传入备份路径即为「从备份恢复」
 *   cfg_save      写参数表；传入备份路径即为「生成备份」
 *   cfg_find      按键查一个参数项，查不到返回 ERR_NOT_FOUND
 *   cfg_list      列出全部参数项
 *   cfg_update    改一项参数值（权限 PERM_CFG_UPDATE）
 *   cfg_validate  校验参数值：预警比例在 0-100、处理流程开关取值合法
 *
 * 待登记枚举值（参数键）
 *   CFG_STOCK_LOW_RATIO     库存预警下限
 *   CFG_STOCK_HIGH_RATIO    库存预警上限
 *   CFG_ORDER_FLOW          订单处理流程开关
 *   CFG_REPORT_CYCLE        报表生成周期
 *
 * 备份/恢复不新增 backup / restore 等白名单外动词，靠 load / save 的路径参数区分。
 */

#endif /* WMS_CFG_H */
