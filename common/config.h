/**
 * @file    config.h
 * @brief   编译期常量与权限开关。只放 #define，不放运行时配置项。
 * @author  黄硕
 * @date    2026-12-05
 * @version 1.0.0
 * @note    与 biz/cfg.h 的分工（解决 config / conf / sysconf 一义多名）：
 *          本文件 = 编译期就定死、运行中不改的值（容量上限、比例阈值、路径长度）
 *          biz/cfg.h = 运行期可改、需要落盘的参数（预警值、单据流程开关）
 *          两者都不得再出现 sysconf 这套第三写法。
 */

#ifndef WMS_CONFIG_H
#define WMS_CONFIG_H

// Warehouse Management System (WMS)
// 表示这是我这个项目的配置宏

// 文件宏
#define WMS_WHFILE_PATH "csv/warehouse.csv"
#define WMS_SIFILE_PATH "csv/stockitem.csv"
#define WMS_ODFILE_PATH "csv/order.csv"
#define WMS_IBFILE_PATH "csv/inbound.csv"
#define WMS_OBFILE_PATH "csv/outbound.csv"

// 数值上限
#define WMS_NUM_HIGH_LIMIT(type) (type)0x3f3f3f3f
#define WMS_NUM_LOW_LIMIT(type) (type)0xc0c0c0c0
#define WMS_EPS 1e-5

// 各种长度限制
#define WMS_MSG_CAP 128
#define WMS_INPUT_CAP 512
#define WMS_CMD_LEN 128
#define WMS_CODE_LEN 64
#define WMS_NAME_LEN 64
#define WMS_TABLE_CAP 32
#define WMS_TABLE_LEN 32
#define WMS_MAX_LINES 512
#define WMS_TABLE_WIDTH 32
#define WMS_PASSWORD_LEN 128

// 快捷操作类宏
#define WMS_BACK "<-"

// 权限管理类宏
#define WMS_ONLY_ADMIN \
if (user != USR_ADMIN) {\
    return ERR_BAD_STATE;\
}
#define WMS_ONLY_KEEPER \
if (user != USR_KEEPER) {\
    return ERR_BAD_STATE;\
}
#define WMS_ONLY_AUDITOR \
if (user != USR_AUDITOR) {\
    return ERR_BAD_STATE;\
}
#define WMS_ADMIN_AND_KEEPER \
if (user != USR_ADMIN && user != USR_KEEPER) {\
    return ERR_BAD_STATE;\
}
#define WMS_ADMIN_AND_AUDITOR \
if (user != USR_ADMIN && user != USR_AUDITOR) {\
    return ERR_BAD_STATE;\
}
#define WMS_ADMIN_AND_KEEPER_AND_AUDITOR \
if (user == USR_GUEST) {\
    return ERR_BAD_STATE;\
}
#define WMS_ALL_VISITOR 

#endif /* WMS_CONFIG_H */
