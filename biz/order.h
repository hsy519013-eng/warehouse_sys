/**
 * @file    order.h
 * @brief   订单管理（需求 C）：订单录入、查询、状态跟踪、审批。
 * @author  黄硕
 * @date    2026-12-04
 * @version 1.0.0
 * @note    前缀归属已定案：od_ = 订单（本模块），ob_ = 出库（outbound.h）。
 *          依据是表 10-3 的权限正例 PERM_OD_APPROVE——审批动作只可能挂在订单上，
 *          出库单走的是审核。naming-rules 示例账本里 od_ 记在 biz_outbound.c 名下，
 *          属规范内部不一致，已在 README 登记修正。
 */

#ifndef WMS_ORDER_H
#define WMS_ORDER_H

#include "../common/types.h"
#include "../common/error_code.h"
#include "../common/config.h"

/*
 * 命名约定
 *   模块前缀  od_            对应需求 C
 *   类型      Order 订单主档、OrderLine 订单明细行
 *   枚举值    OD_ + 状态名
 *   权限宏    PERM_OD_SUBMIT、PERM_OD_APPROVE
 *   取消      od_check2 / od_check / od_do / od_handle / od_process / order_add
 *
 * 待登记函数
 *   od_create     录入订单：类型（采购/销售）、日期、供应商或客户、明细行
 *   od_update     修改未提交的订单
 *   od_submit     提交审批（创建 -> 待审）
 *   od_approve    审批通过或驳回（权限 PERM_OD_APPROVE）
 *   od_commit     过账：状态推进并落库
 *   od_find       按订单编号查一个
 *   od_list       按日期、类型、状态组合查询（多条件用 list，不用 query）
 *   od_validate   入参校验：明细行非空、金额与数量一致、日期合法
 *   od_can_transit 判断当前状态能否推进到目标状态（纯判断，无副作用，用 can_）
 *
 * 待登记枚举值
 *   OD_CREATED    已录入
 *   OD_SUBMITTED  待审批
 *   OD_APPROVED   已审批
 *   OD_COMMITTED  已过账
 *   OD_REJECTED   已驳回
 */

int od_list(void);

#endif /* WMS_ORDER_H */
