/**
 * @file    user.h
 * @brief   用户与角色权限（需求 G-1）：身份恢复与保存、口令变换、登录校验。
 * @author  黄硕
 * @date    2026-12-04
 * @version 1.0.0
 * @note    本模块从原 sysconf 中独立出来。原因：需求 G 明确把「用户管理」列为第 1 项，
 *          而 sysconf 这个名字盖不住 user 概念——一个模块名承载三种职责，属于一名多义。
 *          身份用 enum USER（USR_GUEST / USR_ADMIN / USR_KEEPER / USR_AUDITOR）表示，
 *          不设 PERM_ 权限宏；权限判定集中在 main.c 的 s_is_admin / s_is_staff /
 *          s_is_admin_or_keeper，业务模块不直接判断身份。
 */

#ifndef WMS_USER_H
#define WMS_USER_H

#include <stddef.h>
#include "../common/types.h"

enum USER {
    USR_GUEST = 500,
    USR_ADMIN,
    USR_KEEPER,
    USR_AUDITOR
};

extern enum USER user;

int user_encipher(char *ciphertext, const char *plaintext);
int user_login(const char *warehouse_code);
int user_check(char **warehouse_code);

#endif /* WMS_USER_H */
