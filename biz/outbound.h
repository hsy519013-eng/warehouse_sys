/**
 * @file    outbound.h
 * @brief   出库管理（需求 E）：出库记录、出库查询、出库审核、出库流程控制。
 * @author  赵敏
 * @date    2026-12-04
 * @version 1.0.0
 * @note    本模块用 ob_ 前缀，登记函数见下方原型：出库单增删改查、审核（ob_check，把
 *          OB_IS_CHECKED 改为「是」并按货物名称与规格扣减库存）、未审批列表
 *          （ob_list_unchecked，无记录返回 -1）。
 *          审核通过时联动库存，「拣货」「发货」等后续状态尚未实现。
 *          warehouse_code 为 NULL 时，列表/查找/删改/审核不限制仓库；ob_create 沿用
 *          单据自带的仓库编号，非 NULL 时才用参数覆盖。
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

#endif /* WMS_OUTBOUND_H */
