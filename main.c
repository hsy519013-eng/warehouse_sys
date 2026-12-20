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
#include "common/num.h"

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

static enum Page current_page = MAINPAGE;
static char *warehouse_code = NULL;
static void vision_input(char *input, int size, const char *prompt);
static void vision_system(void);

int main(int argc, char *argv[])
{
    // 初始化
    log_init("./warehouse_sys.log");
    log_save(__func__, __LINE__, ERR_OK, "程序启动");
    
    // 主循环
    if (argc == 2 && str_cmp(argv[1], "--test") == 0) {
        // 测试用处，正式发布时删掉
        vision_system();
        system("pause");
    }
    if (argc == 1) {
        // 只有一个参数则提示缺少参数
        printf("缺少参数, 输入--help查看帮助文档");
    }
    if (argc == 2 && str_cmp(argv[1], "--version") == 0) {
        // 打印版本号
        printf("版本号: 1.0.0\n");
    }
    if (argc == 2 && str_cmp(argv[1], "--help") == 0) {
        // 打印查看帮助文档
        printf("--version               打印版本号\n");
        printf("--help                  查看帮助\n");
        printf("--visionable            显示可视化界面\n");
    }
    if (argc == 2 && str_cmp(argv[1], "--visionable") == 0) {
        // 进入可视化系统
        vision_system();
    }

    // 结束操作
    log_close();
}

void vision_input(char *input, int size, const char *prompt)
{
    int rc = str_load(input, size, prompt);
    if (rc != ERR_OK) {
        err_print(rc);
        log_save(__func__, __LINE__, rc, "str_load读入错误");
    }
}

void vision_system(void)
{
    while(1) {
        system("cls");
        if (current_page == MAINPAGE) {
            // 主页
            menu_print_main(warehouse_code);
            char input[WMS_INPUT_CAP];
            vision_input(input, WMS_INPUT_CAP, "\n请输入功能对应的序号:");
            int code;
            while (1) {
                int rc = num_parse_int(input, &code);
                if (rc == ERR_OK && code >= 0 && code <= 9) {
                    break;
                } else {
                    vision_input(input, WMS_INPUT_CAP, "\n输入非法, 请重新输入功能对应的序号:");
                    continue;
                }
            }
            switch (code) {
            case 0:
                exit(0);
                break;
            case 1:
                current_page = WAREHOUSEPAGE;
                break;
            case 2:
                current_page = STOCKPAGE;
                break;
            case 3:
                current_page = ORDERPAGE;
                break;
            case 4:
                current_page = INBOUNDPAGE;
                break;
            case 5:
                current_page = OUTBOUNDPAGE;
                break;
            case 6:
                current_page = REPORTPAGE;
                break;
            case 7:
                current_page = USERPAGE;
                break;
            case 8:
                current_page = BACKUPPAGE;
                break;
            case 9:
                current_page = NOTICEPAGE;
                break;
            default:
                break;
            }
        } else if (current_page == WAREHOUSEPAGE) {
            // 仓库信息管理页
            menu_print_warehouse(warehouse_code);
            char input[WMS_INPUT_CAP];
            vision_input(input, WMS_INPUT_CAP, "\n请输入功能对应的序号:");
            int code;
            while (1) {
                int rc = num_parse_int(input, &code);
                if (rc == ERR_OK && code >= 0 && code <= 9) {
                    break;
                } else {
                    vision_input(input, WMS_INPUT_CAP, "\n输入非法, 请重新输入功能对应的序号:");
                    continue;
                }
            }
            Warehouse warehouse;
            switch (code) {
            case 0:
                current_page = MAINPAGE;
                break;
            case 1:
                system("cls");
                wh_list();
                system("pause");
                break;
            case 2:
                system("cls");
                vision_input(input, WMS_INPUT_CAP, "请输入仓库编号:");
                while (1) {
                    if (wh_search_code(input) != -1) {
                        vision_input(input, WMS_INPUT_CAP, "编号重复, 请重新输入仓库编号:");
                        continue;
                    } else {
                        str_copy(warehouse.code, input, 0, -1);
                        break;
                    }
                }
                vision_input(input, WMS_INPUT_CAP, "请输入仓库名称:");
                str_copy(warehouse.name, input, 0, -1);
                vision_input(input, WMS_INPUT_CAP, "请输入仓库位置:");
                str_copy(warehouse.location, input, 0, -1);
                vision_input(input, WMS_INPUT_CAP, "请输入仓库面积:");
                while (1) {
                    if (!num_is_int(input)) {
                        vision_input(input, WMS_INPUT_CAP, "面积应该输入整数, 单位为平方米, 请重新输入仓库编号:");
                        continue;
                    } else {
                        num_parse_int(input, &warehouse.area);
                        break;
                    }
                }
                vision_input(input, WMS_INPUT_CAP, "请输入仓库管理员:");
                str_copy(warehouse.manager, input, 0, -1);
                wh_add(&warehouse);
                printf("录入完毕!\n");
                printf("\n录入后信息为如下:\n");
                wh_find(wh_search_code(warehouse.code));
                printf("\n");
                system("pause");
                break;
            case 3:
                system("cls");
                vision_input(input, WMS_INPUT_CAP, "请输入仓库编号:");
                while (1) {
                    if (wh_search_code(input) == -1) {
                        vision_input(input, WMS_INPUT_CAP, "无此编号, 请输入正确的仓库编号:");
                        continue;
                    } else {
                        printf("\n以下为 %s 编号的仓库\n", input);
                        wh_find(wh_search_code(input));
                        printf("\n");
                        str_copy(warehouse.code, input, 0, -1);
                        break;
                    }
                }
                vision_input(input, WMS_INPUT_CAP, "请输入仓库名称:");
                str_copy(warehouse.name, input, 0, -1);
                vision_input(input, WMS_INPUT_CAP, "请输入仓库位置:");
                str_copy(warehouse.location, input, 0, -1);
                vision_input(input, WMS_INPUT_CAP, "请输入仓库面积:");
                while (1) {
                    if (!num_is_int(input)) {
                        vision_input(input, WMS_INPUT_CAP, "面积应该输入整数, 单位为平方米, 请重新输入仓库编号:");
                        continue;
                    } else {
                        num_parse_int(input, &warehouse.area);
                        break;
                    }
                }
                vision_input(input, WMS_INPUT_CAP, "请输入仓库管理员:");
                str_copy(warehouse.manager, input, 0, -1);
                wh_update(wh_search_code(warehouse.code), &warehouse);
                printf("更改完毕!\n");
                printf("\n更改后信息为如下:\n");
                wh_find(wh_search_code(warehouse.code));
                printf("\n");
                system("pause");
                break;
            case 4:
                system("cls");
                vision_input(input, WMS_INPUT_CAP, "请输入要删除的仓库编号:");
                while (1) {
                    if (wh_search_code(input) < 0) {
                        vision_input(input, WMS_INPUT_CAP, "无此编号, 请输入正确的仓库编号:");
                        continue;
                    } else {
                        printf("\n");
                        int remove_row = wh_search_code(input);
                        wh_find(remove_row);
                        vision_input(input, WMS_INPUT_CAP, "请确认删除信息(y / n):");
                        if (str_cmp(input, "y") == 0) {
                            wh_remove(remove_row);
                            break;
                        } else {
                            continue;
                        }
                    }
                }
                printf("\n删除完毕!\n");
                system("pause");
                break;
            case 5:
                system("cls");
                vision_input(input, WMS_INPUT_CAP, "请输入要设定的仓库编号:");
                while (1) {
                    if (wh_search_code(input) < 0) {
                        vision_input(input, WMS_INPUT_CAP, "无此编号, 请输入正确的仓库编号:");
                        continue;
                    } else {
                        if (warehouse_code != NULL) {
                            free(warehouse_code);
                            warehouse_code = NULL;
                        }
                        char *new_warehouse_code = (char*)malloc(sizeof(char) * WMS_CODE_LEN);
                        str_copy(new_warehouse_code, input, 0, -1);
                        warehouse_code = new_warehouse_code;
                        break;
                    }
                }
                printf("\n设定完毕!\n");
                system("pause");
                break;
            case 6:
                break;
            default:
                break;
            }
        } else if (current_page == STOCKPAGE) {
            // 库存管理页
            if (menu_print_stock(warehouse_code) == ERR_BAD_STATE) {
                err_print_action(ERR_BAD_STATE, "请先前往仓库信息设置中设置当前仓库");
                system("pause");
                current_page = MAINPAGE;
                continue;
            }
            char input[WMS_INPUT_CAP];
            vision_input(input, WMS_INPUT_CAP, "\n请输入功能对应的序号:");
            int code;
            while (1) {
                int rc = num_parse_int(input, &code);
                if (rc == ERR_OK && code >= 0 && code <= 9) {
                    break;
                } else {
                    vision_input(input, WMS_INPUT_CAP, "\n输入非法, 请重新输入功能对应的序号:");
                    continue;
                }
            }
            switch (code) {
            case 0:
                current_page = MAINPAGE;
                break;
            case 1:
                break;
            case 2:
                break;
            case 3:
                break;
            case 4:
                break;
            case 5:
                break;
            case 6:
                break;
            case 7:
                break;
            case 8:
                break;
            case 9:
                break;
            default:
                break;
            }
        } else if (current_page == ORDERPAGE) {
            // 订单管理页
            menu_print_order(warehouse_code);
            char input[WMS_INPUT_CAP];
            vision_input(input, WMS_INPUT_CAP, "\n请输入功能对应的序号:");
            int code;
            while (1) {
                int rc = num_parse_int(input, &code);
                if (rc == ERR_OK && code >= 0 && code <= 9) {
                    break;
                } else {
                    vision_input(input, WMS_INPUT_CAP, "\n输入非法, 请重新输入功能对应的序号:");
                    continue;
                }
            }
            switch (code) {
            case 0:
                current_page = MAINPAGE;
                break;
            case 1:
                break;
            case 2:
                break;
            case 3:
                break;
            case 4:
                break;
            case 5:
                break;
            default:
                break;
            }
        } else if (current_page == INBOUNDPAGE) {
            // 入库管理页
            menu_print_inbound(warehouse_code);
            char input[WMS_INPUT_CAP];
            vision_input(input, WMS_INPUT_CAP, "\n请输入功能对应的序号:");
            int code;
            while (1) {
                int rc = num_parse_int(input, &code);
                if (rc == ERR_OK && code >= 0 && code <= 9) {
                    break;
                } else {
                    vision_input(input, WMS_INPUT_CAP, "\n输入非法, 请重新输入功能对应的序号:");
                    continue;
                }
            }
            switch (code) {
            case 0:
                current_page = MAINPAGE;
                break;
            case 1:
                break;
            case 2:
                break;
            case 3:
                break;
            case 4:
                break;
            case 5:
                break;
            default:
                break;
            }
        } else if (current_page == OUTBOUNDPAGE) {
            // 出库管理页
            menu_print_outbound(warehouse_code);
            char input[WMS_INPUT_CAP];
            vision_input(input, WMS_INPUT_CAP, "\n请输入功能对应的序号:");
            int code;
            while (1) {
                int rc = num_parse_int(input, &code);
                if (rc == ERR_OK && code >= 0 && code <= 9) {
                    break;
                } else {
                    vision_input(input, WMS_INPUT_CAP, "\n输入非法, 请重新输入功能对应的序号:");
                    continue;
                }
            }
            switch (code) {
            case 0:
                current_page = MAINPAGE;
                break;
            case 1:
                break;
            case 2:
                break;
            case 3:
                break;
            case 4:
                break;
            case 5:
                break;
            default:
                break;
            }
        } else if (current_page == REPORTPAGE) {
            // 报表统计页
            if(menu_print_report(warehouse_code) == ERR_BAD_STATE) {
                err_print_action(ERR_BAD_STATE, "请先前往仓库信息设置中设置当前仓库");
                system("pause");
                current_page = MAINPAGE;
                continue;
            }
            char input[WMS_INPUT_CAP];
            vision_input(input, WMS_INPUT_CAP, "\n请输入功能对应的序号:");
            int code;
            while (1) {
                int rc = num_parse_int(input, &code);
                if (rc == ERR_OK && code >= 0 && code <= 9) {
                    break;
                } else {
                    vision_input(input, WMS_INPUT_CAP, "\n输入非法, 请重新输入功能对应的序号:");
                    continue;
                }
            }
            switch (code) {
            case 0:
                current_page = MAINPAGE;
                break;
            case 1:
                break;
            case 2:
                break;
            case 3:
                break;
            case 4:
                break;
            default:
                break;
            }
        } else if (current_page == USERPAGE) {
            // 用户与权限页
            menu_print_user(warehouse_code);
            char input[WMS_INPUT_CAP];
            vision_input(input, WMS_INPUT_CAP, "\n请输入功能对应的序号:");
            int code;
            while (1) {
                int rc = num_parse_int(input, &code);
                if (rc == ERR_OK && code >= 0 && code <= 9) {
                    break;
                } else {
                    vision_input(input, WMS_INPUT_CAP, "\n输入非法, 请重新输入功能对应的序号:");
                    continue;
                }
            }
            switch (code) {
            case 0:
                current_page = MAINPAGE;
                break;
            case 1:
                break;
            case 2:
                break;
            case 3:
                break;
            case 4:
                break;
            default:
                break;
            }
        } else if (current_page == BACKUPPAGE) {
            // 数据与备份页
            menu_print_backup(warehouse_code);
            char input[WMS_INPUT_CAP];
            vision_input(input, WMS_INPUT_CAP, "\n请输入功能对应的序号:");
            int code;
            while (1) {
                int rc = num_parse_int(input, &code);
                if (rc == ERR_OK && code >= 0 && code <= 9) {
                    break;
                } else {
                    vision_input(input, WMS_INPUT_CAP, "\n输入非法, 请重新输入功能对应的序号:");
                    continue;
                }
            }
            switch (code) {
            case 0:
                current_page = MAINPAGE;
                break;
            case 1:
                break;
            case 2:
                break;
            case 3:
                break;
            case 4:
                break;
            default:
                break;
            }
        } else if (current_page == NOTICEPAGE) {
            // 通知公告页
            menu_print_notice(warehouse_code);
            char input[WMS_INPUT_CAP];
            vision_input(input, WMS_INPUT_CAP, "\n请输入功能对应的序号:");
            int code;
            while (1) {
                int rc = num_parse_int(input, &code);
                if (rc == ERR_OK && code >= 0 && code <= 9) {
                    break;
                } else {
                    vision_input(input, WMS_INPUT_CAP, "\n输入非法, 请重新输入功能对应的序号:");
                    continue;
                }
            }
            switch (code) {
            case 0:
                current_page = MAINPAGE;
                break;
            case 1:
                break;
            case 2:
                break;
            default:
                break;
            }
        }
    }
}