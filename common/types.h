/**
 * @file    types.h
 * @brief   公共层类型仓库：跨层共享的结构体与枚举的声明位置，不含函数、不含宏。
 * @author  黄硕
 * @date    2026-12-04
 * @version 1.0.0
 * @note    准入标准（防止本文件退化为大杂烩头文件，见规范（五）4）：
 *          只接收被两个及以上模块使用的 struct / enum；单模块私有的类型写在
 *          该模块自己的 .h 里。业务头文件不得互相包含（规范（五）6），需要类型
 *          时一律包含本文件。
 */

#ifndef WMS_TYPES_H
#define WMS_TYPES_H

#include <stddef.h>
#include "config.h"

enum Page {
    MAINPAGE = 000,
    WAREHOUSEPAGE = 110,
    ORDERPAGE = 120,
    INBOUNDPAGE = 130,
    OUTBOUNDPAGE = 140,
    STOCKPAGE = 150,
    REPORTPAGE = 160,
    USERPAGE = 170,
    BACKUPPAGE = 180,
    NOTICEPAGE = 190
};

enum OrderType {
    OD_INBOUND = 10,
    OD_OUTBOUND
};

typedef struct Date {
    int year; 
    int month;
    int day;
} Date;

typedef struct Warehouse {
    char code[WMS_CODE_LEN];
    char name[WMS_NAME_LEN];
    char location[WMS_NAME_LEN];
    int area;
    char manager[WMS_NAME_LEN];
} Warehouse;

typedef struct StockItem {
    char code[WMS_CODE_LEN];
    char name[WMS_NAME_LEN];
    char specification[WMS_NAME_LEN];
    int quantity;
    int low_limit;
    int high_limit;
    int purchase_price;
    int selling_price;
    char warehouse_code[WMS_CODE_LEN];
    char location[WMS_NAME_LEN];
    int is_shelved;
} StockItem;

typedef struct Goods {
    char name[WMS_NAME_LEN];
    char specification[WMS_NAME_LEN];
    int quantity;
    int price;
} Goods;

typedef struct Order {
    char code[WMS_CODE_LEN];
    Date date;
    char partner[WMS_NAME_LEN];
    Goods goods;
    char manager[WMS_NAME_LEN];
    char warehouse_code[WMS_NAME_LEN];
    int is_check;
    enum OrderType order_type;
} Order;

typedef struct InboundNote {
    char code[WMS_CODE_LEN];
    Date date;
    char supplier[WMS_NAME_LEN];
    Goods goods;
    char manager[WMS_NAME_LEN];
    char warehouse_code[WMS_NAME_LEN];
    int is_check;
} InboundNote;

typedef struct OutboundNote {
    char code[WMS_CODE_LEN];
    Date date;
    char customer[WMS_NAME_LEN];
    Goods goods;
    char manager[WMS_NAME_LEN];
    char destination[WMS_NAME_LEN];
    char warehouse_code[WMS_NAME_LEN];
    int is_check;
} OutboundNote;

typedef struct Table {
    int column;
    int data_row;
    char th[WMS_TABLE_CAP][WMS_TABLE_LEN]; // table header
    char td[WMS_MAX_LINES][WMS_TABLE_CAP][WMS_TABLE_LEN]; // table data
} Table;

#endif /* WMS_TYPES_H */
