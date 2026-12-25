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
#include "../common/str.h"
#include "../common/error_code.h"
#include "../common/config.h"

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
    WMS_ALL_VISITOR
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
 * @return  ERR_OK 写入完成；ERR_IO 打开 ./temp/user.bin 失败
 * @note    按 user 取 "USR_ADMIN"/"USR_KEEPER"/"USR_AUDITOR"/"USR_GUEST" 之一，
 *          经 user_encipher 变换后以 "wb" 写入；output 未初始化，fwrite 固定写
 *          WMS_INPUT_CAP 字节，字符串结尾之后的内容也一并落盘；default 分支不赋值，
 *          写入的是未初始化内存；fwrite 与 fclose 的返回值未检查，写失败仍返回 ERR_OK。
 */
int user_login()
{
    WMS_ALL_VISITOR
    FILE *userfile = fopen(".\\temp\\user.bin", "wb");
    if (userfile == NULL) {
        return ERR_IO;
    }
    char output[WMS_INPUT_CAP];
    switch (user) {
    case USR_ADMIN:
        user_encipher(output, "USR_ADMIN");
        break;
    case USR_KEEPER:
        user_encipher(output, "USR_KEEPER");
        break;
    case USR_AUDITOR:
        user_encipher(output, "USR_AUDITOR");
        break;
    case USR_GUEST:
        user_encipher(output, "USR_GUEST");
        break;
    default:
        break;
    }
    fwrite(output, sizeof(char), WMS_INPUT_CAP, userfile);
    fclose(userfile);
    return ERR_OK;
}

/**
 * @brief  从 temp/user.bin 读回密文，还原全局身份 user。
 * @return  ERR_OK 读取并比对完成（未命中任一身份时为 USR_GUEST）；
 *          ERR_IO 打开 ./temp/user.bin 失败
 * @note    读一行后依次用 user_encipher 算出四个身份的密文与输入 str_cmp，命中即改 user；
 *          进入时先把 user 置为 USR_GUEST；未检查 fgets 返回值，文件为空时 input 未初始化
 *          就参与比较；打开失败时直接返回，不改 user。
 */
int user_check()
{
    WMS_ALL_VISITOR
    FILE *userfile = fopen(".\\temp\\user.bin", "rb");
    if (userfile == NULL) {
        return ERR_IO;
    }
    char input[WMS_INPUT_CAP];
    if (fgets(input, WMS_INPUT_CAP, userfile) == NULL) {
        fclose(userfile);
        user = USR_GUEST;
        return ERR_IO;
    }
    char password[WMS_INPUT_CAP];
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
    fclose(userfile);
    return ERR_OK;
}

