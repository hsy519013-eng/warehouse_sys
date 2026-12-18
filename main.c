/**
 * @file    main.c
 * @brief   程序入口：统一代码页、载入配置、主菜单分发。
 * @author  黄硕
 * @date    2026-12-04
 * @version 1.0.0
 * @note    本文件既不属于公共层也不属于业务层，只做装配，不放业务判断。
 *          打印中文前必须在此统一设置控制台代码页（规范（七）末条），其他文件不管。
 */

#include <stdio.h>
#include <stdlib.h>

#include "common/config.h"
#include "common/error_code.h"
#include "common/log.h"
#include "common/types.h"
#include "common/error_msg.h"
#include "common/menu.h"
#include "common/types.h"
#include "common/table.h"
#include "common/csv.h"
#include "common/str.h"

#include "biz/cfg.h"
#include "biz/inbound.h"
#include "biz/notice.h"
#include "biz/order.h"
#include "biz/outbound.h"
#include "biz/report.h"
#include "biz/stock.h"
#include "biz/user.h"
#include "biz/warehouse.h"

/* TODO([姓名], 2026-12-04): 在此实现 int main(void)。
 *   只做四件事：设置代码页 -> log_init -> cfg_load -> 主菜单循环；
 *   菜单分支调用各 biz 模块的入口函数，业务判断一律不进 main（表 10-7 单函数 60 行）；
 *   main 是唯一允许调用 exit 的位置（表 10-6「禁止进程退出」的唯一例外）。 */

int main(int argc, char *argv[])
{
    log_init("./warehouse_sys.log");
    log_save(__func__, __LINE__, ERR_OK, "程序启动");
    menu_print_main(NULL);
    // Table *table_test = (Table*)malloc(sizeof(Table));
    // printf("csv_load_return_code: %d\n", csv_load(table_test, "./csv/warehouse.csv"));
    // table_print_all(table_test);
    // csv_save(table_test, "./csv/warehouse.csv");
    // csv_free(&table_test);
    log_close();
    system("pause");
}