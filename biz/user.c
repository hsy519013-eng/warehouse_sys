/**
 * @file    user.c
 * @brief   用户与角色权限的实现。标识符命名要求见 user.h 顶部注释块。
 * @author  黄硕
 * @date    2026-12-04
 * @version 1.0.0
 */

#include "user.h"
#include <stddef.h>
#include "../common/str.h"
#include "../common/error_code.h"

enum USER user = USR_GUEST;
static char password_exchange[84] = "ZaY&*i=z.<IK0eEgGH^Pnx)3Scv-wb:R@f1jk7+$X>LO;BrtN#(J!6UmW5~yu2D4h9TpoCs`QlA,F_8VdMq";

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
