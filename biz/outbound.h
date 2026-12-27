/**
 * @file    outbound.h
 * @brief   出库管理（需求 E）：出库记录、出库查询、出库审核、出库流程控制。
 * @author  赵敏
 * @date    2026-12-04
 * @version 1.0.0
 * @note    本模块用 ob_ 前缀。流程四步「申请、审批、拣货、发货」中，
 *          「拣货」「发货」若要各自成函数，pick / ship 均不在表 10-3 白名单内——
 *          按状态推进用 ob_commit 表达，或在变更记录登记扩展动词，不得直接取名 ob_pick。
 */

#ifndef WMS_OUTBOUND_H
#define WMS_OUTBOUND_H

#include <stddef.h>
#include "../common/types.h"

enum OntboundCol {
    OB_CODE,
    OB_DATE,
    OB_CUSTOMER,
    OB_NAME,
    OB_SPECIFICATION,
    OB_QUANTITY,
    OB_PRICE,
    OB_MANAGER,
    OB_DESTINATION,
    OB_WAREHOUSE_CODE,
    OB_IS_CHECKED
};

int ob_format(char *dest, OutboundNote *ob_note);
int ob_create(OutboundNote *ob_note, const char *warehouse_code);
int ob_remove(int row, const char *warehouse_code);
int ob_update(int row, OutboundNote *ob_note, const char *warehouse_code);
int ob_check(int row, const char *warehouse_code);
int ob_list(const char *warehouse_code);
int ob_list_unchecked(const char *warehouse_code);
int ob_search(const char *keywords, const char *warehouse_code);
int ob_find(int row, const char *warehouse_code);
int ob_search_code(const char *code, const char *warehouse_code);

/*
 * 待定义函数功能
 *   ob_format          将一条出库单按 outbound.csv 列顺序格式化为一行文本
 *   ob_create          录入一条出库记录并保存到 outbound.csv
 *   ob_remove          按数据行下标删除一条出库记录
 *   ob_update          按数据行下标修改一条出库记录
 *   ob_check           按数据行下标把出库记录标记为已审批（「是」）
 *   ob_list            按条件列出全部出库记录
 *   ob_list_unchecked  列出所有未审批（is_check 为 0）的出库记录
 *   ob_search          按关键字在各列做子串匹配并打印出库记录
 *   ob_find            按数据行下标查看一条出库记录
 *   ob_search_code     按出库单号精确查找一条出库记录
 *   warehouse_code          除 ob_format 外均带该参数：为 NULL 表示不限制仓库（输出全部）；
 *                           非 NULL 只处理属于该仓库的记录；修改/删除/查询时行不属于该仓库
 *                           返回 ERR_NOT_FOUND
 */

#endif /* WMS_OUTBOUND_H */
