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

/*
 * 命名约定（表 10-3 宏行）
 *   配置类宏  WMS_ + 全大写 + 下划线
 *   权限类宏  PERM_ + 模块前缀大写 + 动词     例：PERM_OD_APPROVE
 *   禁止      裸宏 MAX / MAX_SIZE / maxGoods；禁止 camelCase；禁止缩写自造
 *
 * PERM_ 与 ERR_、WMS_ 同级，是「域前缀」而非「模块前缀」——
 * 即使已有 usr_ 用户模块，权限宏仍写 PERM_OD_APPROVE，不得改成 USR_OD_APPROVE。
 *
 * 待登记配置宏
 *   WMS_MAX_GOODS          商品条目上限
 *   WMS_MAX_LINES          单据明细行上限
 *   WMS_STOCK_LOW_RATIO    库存下限预警比例（百分比整数）
 *   WMS_STOCK_HIGH_RATIO   库存上限预警比例（百分比整数）
 *   WMS_PATH_LEN           路径缓冲长度
 *   WMS_MSG_CAP            面向用户提示缓冲长度
 *
 * 待登记权限宏（模块前缀大写 + 白名单动词）
 *   PERM_WH_UPDATE         仓库信息维护（含增删改）
 *   PERM_ST_ADJUST         库存调整
 *   PERM_ST_SCAN           库存盘点
 *   PERM_OD_SUBMIT         订单提交
 *   PERM_OD_APPROVE        订单审批
 *   PERM_IB_COMMIT         入库过账
 *   PERM_OB_APPROVE        出库审批
 *   PERM_RP_PRINT          报表打印
 *   PERM_CFG_UPDATE        系统参数修改
 *   PERM_USR_UPDATE        用户与权限维护
 *   PERM_NOTICE_SUBMIT     通知公告发布
 */

#define WMS_WHFILE_PATH "csv/warehouse.csv"
#define WMS_SIFILE_PATH "csv/stockitem.csv"
#define WMS_IBFILE_PATH "csv/inbound.csv"
#define WMS_OBFILE_PATH "csv/outbound.csv"

#define WMS_NUM_HIGH_LIMIT(type) (type)0x3f3f3f3f
#define WMS_NUM_LOW_LIMIT(type) (type)0xc0c0c0c0
#define WMS_MSG_CAP 128
#define WMS_INPUT_CAP 512
#define WMS_CODE_LEN 64
#define WMS_NAME_LEN 64
#define WMS_TABLE_CAP 32
#define WMS_TABLE_LEN 32
#define WMS_MAX_LINES 512
#define WMS_EPS 1e-5
#define WMS_TABLE_WIDTH 13
#define WMS_TABLE_WIDTH_FORMAT "13"

#endif /* WMS_CONFIG_H */
