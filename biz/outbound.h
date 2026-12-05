/**
 * @file    outbound.h
 * @brief   出库管理（需求 E）：出库记录、出库查询、出库审核、出库流程控制。
 * @author  [姓名]
 * @date    2026-12-04
 * @version 1.0.0
 * @note    前缀 od_ 已判给订单，本模块用 ob_。流程四步「申请、审批、拣货、发货」中，
 *          「拣货」「发货」若要各自成函数，pick / ship 均不在表 10-3 白名单内——
 *          按状态推进用 ob_commit 表达，或在变更记录登记扩展动词，不得直接取名 ob_pick。
 */

#ifndef WMS_OUTBOUND_H
#define WMS_OUTBOUND_H

#include "../common/types.h"
#include "../common/error_code.h"
#include "../common/config.h"

/*
 * 命名约定
 *   模块前缀  ob_            对应需求 E
 *   类型      OutboundNote 出库单
 *   枚举值    OB_ + 状态名
 *   权限宏    PERM_OB_APPROVE
 *   取消      od_ 前缀（那是订单的）、outbound_add、ob_check / ob_handle / ob_del
 *
 * 待登记函数
 *   ob_create     录入出库记录：数量、日期、接收人、目的地
 *   ob_find       按出库单号、日期、接收人查询单条
 *   ob_list       按条件列出出库记录
 *   ob_validate   审核校验：出库理由合法、申请数量不超过可用库存
 *   ob_commit     过账：扣减库存并推进状态（库存不足返回 ERR_STOCK_SHORT）
 *
 * 待登记枚举值
 *   OB_CREATED    已申请
 *   OB_SUBMITTED  待审核
 *   OB_APPROVED   已审核
 *   OB_COMMITTED  已发货
 *   OB_REJECTED   已驳回
 */

#endif /* WMS_OUTBOUND_H */
