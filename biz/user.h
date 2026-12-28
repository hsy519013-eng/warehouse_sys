/**
 * @file    user.h
 * @brief   用户与角色权限（需求 G-1）：账号维护、角色划分、权限判定。
 * @author  黄硕
 * @date    2026-12-04
 * @version 1.0.0
 * @note    本模块从原 sysconf 中独立出来。原因：需求 G 明确把「用户管理」列为第 1 项，
 *          而 sysconf 这个名字盖不住 user 概念——一个模块名承载三种职责，属于一名多义。
 *          权限宏仍写 PERM_xxx，不改写成 USR_xxx：PERM_ 与 ERR_、WMS_ 同级是域前缀，
 *          不归模块所有（见表 10-3 宏行）。
 */

#ifndef WMS_USER_H
#define WMS_USER_H

#include <stddef.h>
#include "../common/types.h"

/*
 * 命名约定
 *   模块前缀  usr_           对应需求 G-1
 *   类型      User 账号（编号、姓名、角色、状态）、Role 角色与权限位
 *   枚举值    USR_ + 角色名
 *   权限宏    PERM_USR_UPDATE
 *   布尔      usr_has_perm（has_ 接名词，判断持有某权限位）
 *   取消      user_manage / usr_check / usr_flag / user2
 *
 * 待登记函数
 *   usr_add       新增账号
 *   usr_update    修改账号信息与角色
 *   usr_remove    删除账号（当前登录账号不得自删，返回 ERR_BAD_STATE）
 *   usr_find      按账号编号查一个
 *   usr_list      列出全部账号
 *   usr_validate  校验账号与角色：编号唯一、角色取值合法
 *   usr_has_perm  判断该用户是否持有指定权限位（纯判断，无副作用）
 *
 * 待登记枚举值（需求 G 点名的三类角色）
 *   USR_ADMIN     管理员
 *   USR_KEEPER    仓库管理员
 *   USR_AUDITOR   仓库审核员（绑定仓库）
 *   USR_DISABLED  已停用
 */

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
