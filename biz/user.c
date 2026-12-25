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

int user_check()
{
    WMS_ALL_VISITOR
    FILE *userfile = fopen(".\\temp\\user.bin", "rb");
    if (userfile == NULL) {
        return ERR_IO;
    }
    char input[WMS_INPUT_CAP];
    fgets(input, WMS_INPUT_CAP, userfile);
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

