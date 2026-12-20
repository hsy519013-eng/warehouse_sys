/**
 * @file    types.h
 * @brief   公共层类型仓库：跨层共享的结构体与枚举的声明位置，不含函数、不含宏。
 * @author  [姓名]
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

/*
 * 命名约定（表 10-3 结构体类型行 / 表 10-4 字段行）
 *   类型名    PascalCase，禁止 _t / _s / _e / _u 后缀
 *   字段名    全小写下划线，语义完整不缩写（禁用 cnt / n / a1 / tmp / ptr）
 *   单位      字段行尾必须注明单位（分 / 件 / 天），见表 10-4
 *   布尔字段  is_ / has_ / can_ 开头，用 int 表达
 *   指针字段  p_ 前缀
 *
 * 待登记类型清单（编码时按此名实现，不允许再起别名）
 *   仓库信息（A）  Warehouse     wh_
 *   库存（B）      StockItem     st_
 *                  StockLog      st_    库存变动流水
 *   订单（C）      Order         od_
 *                  OrderLine     od_    订单明细行
 *   入库（D）      InboundNote   ib_
 *   出库（E）      OutboundNote  ob_
 *   报表（F）      ReportFilter  rp_    报表查询条件
 *   系统设置（G）  CfgItem       cfg_   运行时参数项
 *                  User          usr_
 *                  Role          usr_   角色与权限位
 *   通知（H）      Notice        notice_
 */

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
    int purchase_price;
    int selling_price;
    char warehouse_code[WMS_CODE_LEN];
    char location[WMS_NAME_LEN];
} StockItem;

typedef struct Goods {
    char name[WMS_NAME_LEN];
    char specification[WMS_NAME_LEN];
    int quantity;
    int price;
} Goods;

typedef struct InboundNote {
    char code[WMS_CODE_LEN];
    Date date;
    char supplier[WMS_NAME_LEN];
    Goods goods;
    char manager[WMS_NAME_LEN];
    char warehouse_code[WMS_NAME_LEN];
} InboundNote;

typedef struct OutboundNote {
    char code[WMS_CODE_LEN];
    Date date;
    char customer[WMS_NAME_LEN];
    Goods goods;
    char manager[WMS_NAME_LEN];
    char destination[WMS_NAME_LEN];
    char warehouse_code[WMS_NAME_LEN];
} OutboundNote;

typedef struct Table {
    int column;
    int data_row;
    char th[WMS_TABLE_CAP][WMS_TABLE_LEN]; // table header
    char td[WMS_MAX_LINES][WMS_TABLE_CAP][WMS_TABLE_LEN]; // table data
} Table;



#endif /* WMS_TYPES_H */
