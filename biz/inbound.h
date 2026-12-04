/**
 * @file    inbound.h
 * @brief   入库管理（需求 D）：入库记录、入库查询、入库验收、入库流程控制。
 * @author  [姓名]
 * @date    2026-12-04
 * @version 1.0.0
 * @note    「上架」这一步的取名需要先定案：规范表 10-3 的函数正例写的是 ib_shelve，
 *          但 shelve 不在同表的动词白名单内（白名单 22 个动词里没有它）。两种处置：
 *          1) 上架含状态推进 + 写库存，用 ib_commit（白名单内，推荐，不必扩表）；
 *          2) 必须与 ib_commit 区分时，在 00-文档/04-变更记录.md 把 shelve 登记为
 *             白名单扩展，并在文件里注明扩展理由。
 *          未登记之前，一律用 ib_commit。
 */

#ifndef WMS_INBOUND_H
#define WMS_INBOUND_H

#include "../common/types.h"
#include "../common/error_code.h"
#include "../common/config.h"

/*
 * 命名约定
 *   模块前缀  ib_            对应需求 D
 *   类型      InboundNote 入库单
 *   枚举值    IB_ + 状态名
 *   权限宏    PERM_IB_COMMIT
 *   取消      inbound_add（应 ib_add）、ib_do_receive / ib_handle / ib_check
 *
 * 待登记函数
 *   ib_create     录入入库记录：数量、日期、负责人、来源
 *   ib_find       按入库单号、日期、负责人查询单条
 *   ib_list       按条件列出入库记录
 *   ib_validate   验收校验：数量与到货单一致、质量状态合法（只校验，不改状态）
 *   ib_commit     过账：确认收货并写入库存（内部逐行调 st_adjust，失败按副本回滚）
 *
 * 待登记枚举值
 *   IB_CREATED    已建单
 *   IB_RECEIVED   已收货
 *   IB_VALIDATED  已验收
 *   IB_SHELVED    已上架（此值名沿用规范表 10-3 的 IB_SHELVED 正例）
 */

#endif /* WMS_INBOUND_H */
