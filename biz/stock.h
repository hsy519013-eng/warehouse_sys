/**
 * @file    stock.h
 * @brief   库存管理（需求 B）：商品管理、库存盘点、库存预警、库存调整。
 * @author  [姓名]
 * @date    2026-12-04
 * @version 1.0.0
 * @note    需求 B 有四个子功能，本模块将来极可能触到表 10-7 的单文件 600 行上限。
 *          超限时按子功能拆文件（stock_scan.c 盘点、stock_warn.c 预警），前缀仍为 st_，
 *          不得出现 stock2.c 这种编号尾巴（反面模式 #3）。
 */

#ifndef WMS_STOCK_H
#define WMS_STOCK_H

#include "../common/types.h"
#include "../common/error_code.h"
#include "../common/config.h"

/*
 * 命名约定
 *   模块前缀  st_            对应需求 B
 *   类型      StockItem 库存商品、StockLog 库存变动流水
 *   枚举值    ST_ + 状态名
 *   权限宏    PERM_ST_ADJUST（调整）、PERM_ST_SCAN（盘点）
 *   取消      stock_check / stock_verify / stock_query / stock2
 *
 * 盘点统一用 scan，不用 check（表 10-3 动词白名单：check 不在，scan 在）
 *
 * 语序说明：规范表 10-3 的函数正例写作 st_warn_scan，其结构是「前缀_名词_动词」，
 *   与同表规则「模块前缀_动词_名词」及 wh_add / od_commit 等实例不符。此处按规则取
 *   st_scan_warn，并在 README「规范内部不一致」一节登记，待规范修订后统一。
 *
 * 待登记函数
 *   st_add         录入商品（编号、名称、规格、数量、进价、售价、库位）
 *   st_update      修改商品信息
 *   st_remove      删除商品
 *   st_find        按商品编号查库存
 *   st_list        按仓库列出商品
 *   st_scan        执行盘点：实际数量与系统数量核对，产出差异
 *   st_scan_warn   盘点差异与上下限预警一并扫描
 *   st_adjust      库存调整：按调整原因改数量，同时写 StockLog
 *   st_validate    入参校验：数量非负、价格非负、库位格式
 *
 * 待登记枚举值
 *   ST_NORMAL      库存正常
 *   ST_LOW         低于下限
 *   ST_HIGH        高于上限
 *   ST_SCAN_DIFF   盘点有差异
 */

#endif /* WMS_STOCK_H */
