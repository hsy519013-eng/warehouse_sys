/**
 * @file    inbound.h
 * @brief   入库管理（需求 D）：入库记录、入库查询、入库验收、入库流程控制。
 * @author  赵敏
 * @date    2026-12-04
 * @version 1.0.0
 * @note    本模块用 ib_ 前缀，登记函数见下方原型：入库单增删改查、审核（ib_check，把
 *          IB_IS_CHECKED 改为「是」并按货物名称与规格增加库存）、未审批列表
 *          （ib_list_unchecked，无记录返回 -1）。
 *          审核通过时联动库存，上架由 stock 模块的 st_update_shelved 完成。
 *          warehouse_code 为 NULL 时，列表/查找/删改/审核不限制仓库；ib_create 沿用
 *          单据自带的仓库编号，非 NULL 时才用参数覆盖。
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

#endif /* WMS_INBOUND_H */
