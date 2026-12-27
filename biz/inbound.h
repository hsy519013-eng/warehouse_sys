/**
 * @file    inbound.h
 * @brief   入库管理（需求 D）：入库记录、入库查询、入库验收、入库流程控制。
 * @author  赵敏
 * @date    2026-12-04
 * @version 1.0.0
 * @note    本模块用 ib_ 前缀。「上架」这一步的取名需要先定案：规范表 10-3 的函数正例写的是 ib_shelve，
 *          但 shelve 不在同表的动词白名单内（白名单 22 个动词里没有它）。两种处置：
 *          1) 上架含状态推进 + 写库存，用 ib_commit（白名单内，推荐，不必扩表）；
 *          2) 必须与 ib_commit 区分时，在 00-文档/04-变更记录.md 把 shelve 登记为
 *             白名单扩展，并在文件里注明扩展理由。
 *          未登记之前，一律用 ib_commit。
 */

#ifndef WMS_INBOUND_H
#define WMS_INBOUND_H

#include <stddef.h>
#include "../common/types.h"

enum InboundCol {
    IB_CODE,
    IB_DATE,
    IB_SUPPLIER,
    IB_NAME,
    IB_SPECIFICATION,
    IB_QUANTITY,
    IB_PRICE,
    IB_MANAGER,
    IB_WAREHOUSE_CODE,
    IB_IS_CHECKED
};

int ib_format(char *dest, InboundNote *ib_note);
int ib_create(InboundNote *ib_note, const char *warehouse_code);
int ib_remove(int row, const char *warehouse_code);
int ib_update(int row, InboundNote *ib_note, const char *warehouse_code);
int ib_check(int row, const char *warehouse_code);
int ib_list(const char *warehouse_code);
int ib_list_unchecked(const char *warehouse_code);
int ib_search(const char *keywords, const char *warehouse_code);
int ib_find(int row, const char *warehouse_code);
int ib_search_code(const char *code, const char *warehouse_code);

/*
 * 待定义函数功能
 *   ib_format          将一条入库单按 inbound.csv 列顺序格式化为一行文本
 *   ib_create          录入一条入库记录并保存到 inbound.csv
 *   ib_remove          按数据行下标删除一条入库记录
 *   ib_update          按数据行下标修改一条入库记录
 *   ib_check           按数据行下标把入库记录标记为已审批（「是」）
 *   ib_list            按条件列出全部入库记录
 *   ib_list_unchecked  列出所有未审批（is_checked 为 0）的入库记录
 *   ib_search          按关键字在各列做子串匹配并打印入库记录
 *   ib_find            按数据行下标查看一条入库记录
 *   ib_search_code     按入库单号精确查找一条入库记录
 *   warehouse_code     除 ib_format 外均带该参数：为 NULL 表示不限制仓库（输出全部）；
 *                      非 NULL 只处理属于该仓库的记录；修改/删除/查询时行不属于该仓库
 *                      返回 ERR_NOT_FOUND
 */

#endif /* WMS_INBOUND_H */
