/**
 * @file    user.c
 * @brief   用户与角色权限的实现。标识符命名要求见 user.h 顶部注释块。
 * @author  [姓名]
 * @date    2026-12-04
 * @version 1.0.0
 */

#include "user.h"

#include <stddef.h>

#include "../common/csv.h"
#include "../common/error_msg.h"
#include "../common/log.h"

/* TODO([姓名], 2026-12-04): 按 user.h 登记的清单实现函数体。
 *   usr_has_perm 是纯判断，返回 1/0 且不改任何状态；返回错误码的校验走 usr_validate；
 *   校验失败的提示只写"账号或密码不正确"，不区分是哪一项错，避免探测账号是否存在；
 *   密码不得明文落 CSV，具体存储方式不在命名职责内，但日志里禁止打印密码原文。 */
