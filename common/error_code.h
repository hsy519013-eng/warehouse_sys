/**
 * @file    error_code.h
 * @brief   全局返回码。所有可能失败的函数返回 int，0 为成功，负值为本文件的码。
 * @author  黄硕
 * @date    2026-12-04
 * @version 1.0.0
 * @note    ERR_ 是域前缀，不归任何业务模块所有，因此不写 WH_ERR_XXX 这类重复。
 *          返回码统一约定见规范表 10-6「返回码统一」行。
 */

#ifndef WMS_ERROR_CODE_H
#define WMS_ERROR_CODE_H

enum ErrorCode{
    ERR_OK = 0,             // 成功
    ERR_NULL_PTR = -519,    // 空指针入参
    ERR_INVALID_ARG,        // 参数越界或格式非法
    ERR_OVERFLOW,           // 数字可能溢出
    ERR_NOT_FOUND,          // 记录不存在
    ERR_BAD_STATE,          // 当前状态不允许该操作
    ERR_DUP_KEY,            // 主键重复
    ERR_NO_PERM,            // 权限不足
    ERR_STOCK_SHORT,        // 库存不足
    ERR_IO,                 // 文件读写失败
    ERR_NO_MEM,             // 内存分配失败
    ERR_BUF_SMALL,          // 出参缓冲不足
    ERR_CONFIG,             // 配置项缺失或非法
    ERR_LINES_EXCEED        // 表行数量达到上限
};

#endif /* WMS_ERROR_CODE_H */
