/**
 * @file    user.c
 * @brief   用户与角色权限的实现。标识符命名要求见 user.h 顶部注释块。
 * @author  黄硕
 * @date    2026-12-04
 * @version 1.0.0
 */

#include "user.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "../common/str.h"
#include "../common/error_code.h"
#include "../common/config.h"
#include "warehouse.h"

enum USER user = USR_GUEST;
static char password_exchange[84] = "ZaY&*i=z.<IK0eEgGH^Pnx)3Scv-wb:R@f1jk7+$X>LO;BrtN#(J!6UmW5~yu2D4h9TpoCs`QlA,F_8VdMq";

/**
 * @brief  按固定字符表对明文做可逆替换，生成一段密文。
 * @param[out] ciphertext  接收密文的缓冲，容量至少为明文长度 + 1，由调用方保证
 * @param[in]  plaintext   待变换的明文（C 字符串，按字节逐个处理，中文按 GBK 字节计）
 * @return  ERR_OK 成功；ERR_NULL_PTR ciphertext 或 plaintext 为 NULL
 * @note    从明文末尾向前取字节，用 (字节值 + i + 128 + 13) % 83 作下标查
 *          password_exchange，写入 ciphertext[i] 后补 '\0'；不检查 ciphertext 容量，
 *          明文过长会写越界；+128 依赖 char 为有符号，换平台后下标会变；
 *          下标模数 83 与数组声明长度 84 是两处独立数字，改表时需同步。
 */
int user_encipher(char *ciphertext, const char *plaintext)
{
    if (ciphertext == NULL || plaintext == NULL) {
        return ERR_NULL_PTR;
    }
    int len = str_len(plaintext);
    for (int i = 0; i < len; i++) {
        ciphertext[i] = password_exchange[(plaintext[len - i - 1] + i + 128 + 13) % 83];
    }
    ciphertext[len] = '\0';
    return ERR_OK;
}

/**
 * @brief  把全局身份 user 加密后保存到 temp/user.bin，供下次启动恢复身份。
 * @param[in]  warehouse_code  当前仓库编号；USR_KEEPER、USR_AUDITOR 必须提供且仓库存在，
 *                             USR_ADMIN 可为 NULL（不记录当前仓库），USR_GUEST 忽略
 * @return  ERR_OK 写入完成；ERR_IO 打开文件、写入或关闭失败；ERR_INVALID_ARG
 *          USR_KEEPER 或 USR_AUDITOR 时 warehouse_code 为空或仓库不存在；ERR_BAD_STATE user 非法
 * @note    按 user 取 "USR_ADMIN"/"USR_KEEPER"/"USR_AUDITOR"/"USR_GUEST" 之一，
 *          经 user_encipher 变换后按行写入：第一行为角色密文；USR_KEEPER、USR_AUDITOR
 *          第二行为绑定仓库编号；USR_ADMIN 且 warehouse_code 非空时第二行保存其当前仓库；
 *          与 user_check 的行式读取一一对应。
 */
int user_login(const char *warehouse_code)
{
    if ((user == USR_KEEPER || user == USR_AUDITOR) && (warehouse_code == NULL || wh_search_code(warehouse_code) < 0)) {
        return ERR_INVALID_ARG;
    }
    const char *role_text = NULL;
    switch (user) {
    case USR_ADMIN:
        role_text = "USR_ADMIN";
        break;
    case USR_KEEPER:
        role_text = "USR_KEEPER";
        break;
    case USR_AUDITOR:
        role_text = "USR_AUDITOR";
        break;
    case USR_GUEST:
        role_text = "USR_GUEST";
        break;
    default:
        return ERR_BAD_STATE;
    }
    FILE *userfile = fopen(".\\temp\\user.bin", "wb");
    if (userfile == NULL) {
        return ERR_IO;
    }
    char output[WMS_INPUT_CAP];
    user_encipher(output, role_text);
    int rc = fprintf(userfile, "%s\n", output);
    if (rc >= 0 && (user == USR_KEEPER || user == USR_AUDITOR)) {
        rc = fprintf(userfile, "%s\n", warehouse_code);
    } else if (rc >= 0 && user == USR_ADMIN && warehouse_code != NULL) {
        rc = fprintf(userfile, "%s\n", warehouse_code);
    }
    if (fclose(userfile) != 0 || rc < 0) {
        return ERR_IO;
    }
    return ERR_OK;
}

/**
 * @brief  从 temp/user.bin 读回密文，还原全局身份 user 与当前仓库编号。
 * @param[out] warehouse_code  二级指针；USR_KEEPER、USR_AUDITOR 写入其绑定仓库编号，
 *                             USR_ADMIN 有记录时写入其当前仓库编号（容量 WMS_CODE_LEN）；
 *                             传入非 NULL 指针地址，可传 &ptr
 * @return  ERR_OK 读取并比对完成（未命中任一身份时为 USR_GUEST）；
 *          ERR_IO 打开文件、读取失败或仓库管理员/仓库审核员缺少仓库编号；
 *          ERR_NO_MEM 分配仓库编号失败；ERR_INVALID_ARG 仓库编号过长
 * @note    按行读取：第一行是角色密文，依次用 user_encipher 算出四个身份的密文与
 *          str_cmp 比对；命中 USR_KEEPER 或 USR_AUDITOR 时再读第二行作为仓库编号并
 *          拷入新分配内存；命中 USR_ADMIN 时若存在合法的第二行也读作当前仓库；
 *          替换 *warehouse_code 原有的堆内存；文件为空时把 user 置为 USR_GUEST
 *          并返回 ERR_IO；打开失败时直接返回，不改 user。
 */
int user_check(char **warehouse_code)
{
    FILE *userfile = fopen(".\\temp\\user.bin", "rb");
    if (userfile == NULL) {
        return ERR_IO;
    }
    char input[WMS_INPUT_CAP];
    if (fgets(input, sizeof(input), userfile) == NULL) {
        fclose(userfile);
        user = USR_GUEST;
        return ERR_IO;
    }
    if (str_trim(input) != ERR_OK) {
        fclose(userfile);
        user = USR_GUEST;
        return ERR_IO;
    }
    char password[WMS_INPUT_CAP];
    char *new_warehouse_code = NULL;
    user = USR_GUEST;
    user_encipher(password, "USR_ADMIN");
    if (str_cmp(password, input) == 0) {
        user = USR_ADMIN;
    }
    user_encipher(password, "USR_KEEPER");
    if (str_cmp(password, input) == 0) {
        user = USR_KEEPER;
    }
    user_encipher(password, "USR_AUDITOR");
    if (str_cmp(password, input) == 0) {
        user = USR_AUDITOR;
    }
    user_encipher(password, "USR_GUEST");
    if (str_cmp(password, input) == 0) {
        user = USR_GUEST;
    }
    if (user == USR_KEEPER || user == USR_AUDITOR || user == USR_ADMIN) {
        if (fgets(input, sizeof(input), userfile) != NULL && str_trim(input) == ERR_OK) {
            int code_len = str_len(input);
            if (code_len > 0 && code_len < WMS_CODE_LEN) {
                new_warehouse_code = (char*)malloc(sizeof(char) * WMS_CODE_LEN);
                if (new_warehouse_code == NULL) {
                    fclose(userfile);
                    user = USR_GUEST;
                    return ERR_NO_MEM;
                }
                str_copy(new_warehouse_code, input, 0, -1);
            } else if (user == USR_KEEPER || user == USR_AUDITOR) {
                fclose(userfile);
                user = USR_GUEST;
                return ERR_INVALID_ARG;
            }
        } else if (user == USR_KEEPER || user == USR_AUDITOR) {
            fclose(userfile);
            user = USR_GUEST;
            return ERR_IO;
        }
    }
    fclose(userfile);
    if ((user == USR_KEEPER || user == USR_AUDITOR || user == USR_ADMIN) && warehouse_code != NULL) {
        free(*warehouse_code);
        *warehouse_code = new_warehouse_code;
    } else {
        free(new_warehouse_code);
    }
    return ERR_OK;
}
