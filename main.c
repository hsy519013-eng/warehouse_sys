/**
 * @file    main.c
 * @brief   程序入口：统一代码页、载入配置、主菜单分发。
 * @author  黄硕
 * @date    2026-12-04
 * @version 1.0.0
 * @note    本文件既不属于公共层也不属于业务层，只做装配，不放业务判断。
 *          规范（七）末条要求在此统一设置控制台代码页，当前尚未调用设置函数，中文输出
 *          依赖运行环境默认代码页。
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
#include "common/date.h"

#include "biz/inbound.h"
#include "biz/outbound.h"
#include "biz/report.h"
#include "biz/stock.h"
#include "biz/user.h"
#include "biz/warehouse.h"
#include "biz/backup.h"

static enum Page current_page = MAINPAGE;
static char *warehouse_code = NULL;
static void s_console_parse(int argc, char *argv[]);
static void s_vision_input(char *input, int size, const char *prompt);
static void s_set_warehouse_code(const char *new_code);
static void s_vision_system(void);

/**
 * @brief  判断当前身份是否为管理员。
 * @return  1 是管理员；0 不是
 * @note    只读全局 user，不修改状态。
 */
static int s_is_admin(void)
{
    return user == USR_ADMIN;
}

/**
 * @brief  判断当前身份是否属于员工身份（管理员、仓库管理员、仓库审核员）。
 * @return  1 是员工身份；0 是访客
 * @note    只读全局 user，不修改状态。
 */
static int s_is_staff(void)
{
    return user == USR_ADMIN || user == USR_KEEPER || user == USR_AUDITOR;
}

/**
 * @brief  判断当前身份是否可以管理库存（管理员或仓库管理员）。
 * @return  1 是管理员或仓库管理员；0 不是
 * @note    只读全局 user，不修改状态。
 */
static int s_is_admin_or_keeper(void)
{
    return user == USR_ADMIN || user == USR_KEEPER;
}

/**
 * @brief  程序入口：初始化日志，把命令行参数交给 s_console_parse 分发，结束时关闭日志。
 * @param[in]  argc  命令行参数个数
 * @param[in]  argv  命令行参数数组
 * @return  0 正常结束
 * @note    只做初始化与分发，业务判断交给各 biz 模块；
 *          命令行参数全部交给 s_console_parse，支持 --test、--visionable（进入可视化界面）、
 *          --version、--help，以及 -wh、-bk、-u、-ib、-ob、-s、-rp 七组子命令。
 */
int main(int argc, char *argv[])
{
    log_init("./warehouse_sys.log");
    log_save(__func__, __LINE__, ERR_OK, "程序启动");
    user_check(&warehouse_code);
    s_console_parse(argc, argv);
    log_close();
}

/**
 * @brief  解析命令行参数，按参数分发到版本、帮助、可视化界面以及仓库、备份管理命令。
 * @param[in]  argc  命令行参数个数
 * @param[in]  argv  命令行参数数组，argv[0] 为程序名，argv[1] 起为实际参数
 * @return  无；命令执行结果直接打印到控制台，参数缺失或非法时打印对应提示后返回
 * @note    参数解析、提示文案与调用编排都在本函数，数据读写委托给 wh_*、ib_*、ob_*、
 *          bak_*、user_*；--test 进入可视化。权限规则：--version/--help/--visionable/--test、
 *          -u 的 --help/--status/--set*、-ib/-ob 的 --help/--add 全部身份可用；
 *          -wh 的 --warehouse/-w，-ib/-ob 的 --list/--remove/--change/--check，-s 的 --help/
 *          --list/--check（不带 -c）与 -rp 整组，限管理员、仓库管理员、仓库审核员；
 *          -wh 其余子命令、-bk 整组、-u 的 --getkeeper/--getauditor 仅管理员；
 *          -s 的 --add/--remove/--change/--check -c/--shelf 仅管理员与仓库管理员。
 *          -wh 新增 --nowcode [仓库编码]（仅管理员，修改并保存管理员当前仓库）；
 *          -u 的 --setauditor [姓名] [仓库编码] [密码]、--getauditor [姓名] [仓库编码]
 *          要求仓库审核员绑定仓库。仓库管理员、仓库审核员、设置过当前仓库的管理员才有
 *          仓库编号；-s/-rp 无仓库时提示先设置（管理员可用 -wh --nowcode 设置）。
 *          无权限打印"权限不足"；缺参打印"缺少参数"，参数非法打印"参数错误"，两者分开提示。
 */
void s_console_parse(int argc, char *argv[])
{
    for (int i = 1; i < argc; i++) {
        int is_path_arg = 0;
        if (str_cmp(argv[1], "-s") == 0 && argc >= 3 &&
            (str_cmp(argv[2], "--check") == 0 || str_cmp(argv[2], "-C") == 0)) {
            is_path_arg = (argc >= 4 && str_cmp(argv[3], "-c") == 0) ? (i == 4) : (i == 3);
        }
        if (!is_path_arg && str_cmp(argv[1], "-u") != 0 && str_cmp(argv[1], "-bk") != 0 &&
            str_len(argv[i]) >= WMS_NAME_LEN) {
            printf("参数错误: 参数过长\n");
            return;
        }
    }
    if (argc == 1) {
        printf("缺少参数, 输入--help查看帮助文档\n");
    } else if (argc == 2 && str_cmp(argv[1], "--test") == 0) {
        s_vision_system();
        system("pause");
    } else if (argc == 2 && str_cmp(argv[1], "--version") == 0) {
        printf("版本号: 1.0.0\n");
    } else if (argc == 2 && str_cmp(argv[1], "--help") == 0) {
        printf("--version               打印版本号\n");
        printf("--help                  查看帮助\n");
        printf("--visionable            显示可视化界面\n");
        printf("-wh                     仓库信息管理\n");
        printf("-ib                     入库订单管理\n");
        printf("-ob                     出库订单管理\n");
        printf("-s                      库存信息管理\n");
        printf("-rp                     报表统计\n");
        printf("-bk                     仓库备份管理\n");
        printf("-u                      用户权限管理\n");
    } else if (argc == 2 && str_cmp(argv[1], "--visionable") == 0) {
        s_vision_system();
    } else if (str_cmp(argv[1], "-wh") == 0) {
        if (argc >= 3 && (str_cmp(argv[2], "--warehouse") == 0 || str_cmp(argv[2], "-w") == 0)) {
            if (!s_is_staff()) {
                printf("权限不足\n");
                return;
            }
            if (argc != 3) {
                printf("参数错误\n");
            } else if (warehouse_code == NULL) {
                printf("当前仓库: 全部仓库\n");
            } else {
                printf("当前仓库: %s\n", warehouse_code);
            }
            return;
        }
        if (user != USR_ADMIN) {
            printf("权限不足\n");
            return;
        }
        if (argc == 2) {
            printf("缺少参数, 输入--help查看帮助文档\n");
        } else if (str_cmp(argv[2], "--help") == 0) {
            if (argc != 3) {
                printf("参数错误\n");
            } else {
                printf("--list                      列出仓库信息\n");
                printf("--add                       添加新仓库\n");
                printf("--remove                    删除仓库\n");
                printf("--change                    更改仓库信息\n");
                printf("--warehouse                 查看当前仓库\n");
                printf("--nowcode [仓库编码]        修改当前仓库\n");
                printf("\n其中 --list/--add/--remove/--change/--warehouse 可缩写成 -l -a -r -c -w\n");
            }
        } else if (str_cmp(argv[2], "--nowcode") == 0) {
            if (argc < 4) {
                printf("缺少参数\n");
                printf("[仓库编码]\n");
            } else if (argc > 4) {
                printf("参数错误\n");
            } else if (wh_search_code(argv[3]) < 0) {
                printf("仓库不存在\n");
            } else {
                s_set_warehouse_code(argv[3]);
                if (user_login(warehouse_code) != ERR_OK) {
                    printf("修改失败\n");
                } else {
                    printf("当前仓库已修改为: %s\n", warehouse_code);
                }
            }
        } else if (str_cmp(argv[2], "--list") == 0 || str_cmp(argv[2], "-l") == 0) {
            if (argc < 4) {
                printf("缺少参数\n");
                printf("-a           查看全部仓库\n");
                printf("-s [关键字]  查看含关键词的仓库\n");
            } else if (str_cmp(argv[3], "-a") == 0) {
                wh_list();
            } else if (str_cmp(argv[3], "-s") == 0) {
                if (argc < 5) {
                    printf("缺少参数\n");
                    printf("-s [关键字]  查看含关键词的仓库\n");
                } else {
                    wh_search(argv[4]);
                }
            } else {
                printf("参数错误\n");
                printf("-a           查看全部仓库\n");
                printf("-s [关键字]  查看含关键词的仓库\n");
            }
        } else if (str_cmp(argv[2], "--add") == 0 || str_cmp(argv[2], "-a") == 0) {
            if (argc < 8) {
                printf("缺少参数\n");
                printf("[仓库编码] [仓库名称] [仓库位置] [仓库面积] [仓库管理员]\n");
            } else if (wh_search_code(argv[3]) >= 0) {
                printf("仓库已存在\n");
            } else if (!num_is_int(argv[6])) {
                printf("参数错误: 面积非数字\n");
            } else {
                Warehouse warehouse;
                char area_text[WMS_INPUT_CAP];
                char *p_area;
                int area = 0;
                int sign = 1;
                str_copy(area_text, argv[6], 0, -1);
                str_trim(area_text);
                p_area = area_text;
                if (*p_area == '-') {
                    sign = -1;
                    p_area++;
                }
                while (*p_area != '\0') {
                    area = area * 10 + (*p_area - '0');
                    p_area++;
                }
                str_copy(warehouse.code, argv[3], 0, -1);
                str_copy(warehouse.name, argv[4], 0, -1);
                str_copy(warehouse.location, argv[5], 0, -1);
                str_copy(warehouse.manager, argv[7], 0, -1);
                warehouse.area = sign * area;
                if (wh_add(&warehouse) != ERR_OK) {
                    printf("录入失败\n");
                    return;
                }
                printf("录入完毕!\n");
                int add_row = wh_search_code(warehouse.code);
                if (add_row >= 0) {
                    wh_find(add_row);
                }
            }
        } else if (str_cmp(argv[2], "--remove") == 0 || str_cmp(argv[2], "-r") == 0) {
            if (argc < 4) {
                printf("缺少参数\n");
                printf("[仓库编码]\n");
            } else {
                int row = wh_search_code(argv[3]);
                if (row < 0) {
                    printf("仓库不存在\n");
                } else {
                    wh_remove(row);
                    printf("删除完毕!\n");
                }
            }
        } else if (str_cmp(argv[2], "--change") == 0 || str_cmp(argv[2], "-c") == 0) {
            if (argc < 4) {
                printf("缺少参数\n");
                printf("第一个参数:[仓库编码]\n");
                printf("后面每两个参数为一组:\n");
                printf("[-字段名] [新值]\n");
                printf("字段名可选: -name -location -area -manager\n");
            } else if ((argc - 4) % 2 != 0) {
                printf("缺少参数\n");
                printf("字段 %s 缺少新值\n", argv[argc - 1]);
                printf("字段名可选: -name -location -area -manager\n");
            } else {
                int row = wh_search_code(argv[3]);
                if (row < 0) {
                    printf("仓库不存在\n");
                } else {
                    Table *p_table = (Table*)malloc(sizeof(Table));
                    Warehouse warehouse;
                    char area_text[WMS_INPUT_CAP];
                    char *p_area;
                    int area = 0;
                    int sign = 1;
                    int valid = 1;
                    if (p_table == NULL) {
                        printf("更改失败\n");
                        return;
                    }
                    if (csv_load(p_table, WMS_WHFILE_PATH) != ERR_OK) {
                        csv_free(&p_table);
                        printf("更改失败\n");
                        return;
                    }
                    str_copy(warehouse.code, p_table->td[row][WH_CODE], 0, -1);
                    str_copy(warehouse.name, p_table->td[row][WH_NAME], 0, -1);
                    str_copy(warehouse.location, p_table->td[row][WH_LOCATION], 0, -1);
                    str_copy(warehouse.manager, p_table->td[row][WH_MANAGER], 0, -1);
                    str_copy(area_text, p_table->td[row][WH_AREA], 0, -1);
                    str_trim(area_text);
                    p_area = area_text;
                    if (*p_area == '-') {
                        sign = -1;
                        p_area++;
                    }
                    while (*p_area != '\0') {
                        area = area * 10 + (*p_area - '0');
                        p_area++;
                    }
                    warehouse.area = sign * area;
                    csv_free(&p_table);
                    for (int i = 4; i + 1 < argc; i += 2) {
                        if (str_cmp(argv[i], "-name") == 0) {
                            str_copy(warehouse.name, argv[i + 1], 0, -1);
                        } else if (str_cmp(argv[i], "-location") == 0) {
                            str_copy(warehouse.location, argv[i + 1], 0, -1);
                        } else if (str_cmp(argv[i], "-manager") == 0) {
                            str_copy(warehouse.manager, argv[i + 1], 0, -1);
                        } else if (str_cmp(argv[i], "-area") == 0) {
                            if (!num_is_int(argv[i + 1])) {
                                printf("参数错误: 面积非数字\n");
                                valid = 0;
                                break;
                            }
                            str_copy(area_text, argv[i + 1], 0, -1);
                            str_trim(area_text);
                            area = 0;
                            sign = 1;
                            p_area = area_text;
                            if (*p_area == '-') {
                                sign = -1;
                                p_area++;
                            }
                            while (*p_area != '\0') {
                                area = area * 10 + (*p_area - '0');
                                p_area++;
                            }
                            warehouse.area = sign * area;
                        } else {
                            printf("参数错误: 未知字段 %s\n", argv[i]);
                            valid = 0;
                            break;
                        }
                    }
                    if (valid) {
                        wh_update(row, &warehouse);
                        printf("更改完毕!\n");
                        wh_find(row);
                    }
                }
            }
        } else {
            printf("参数错误\n");
        }
    } else if (str_cmp(argv[1], "-bk") == 0) {
        if (user != USR_ADMIN) {
            printf("权限不足\n");
            return;
        }
        if (argc == 2) {
            printf("缺少参数, 输入--help查看帮助文档\n");
        } else if (str_cmp(argv[2], "--help") == 0) {
            if (argc != 3) {
                printf("参数错误\n");
            } else {
                printf("--list                       列出已有备份\n");
                printf("--save                       生成一份新备份\n");
                printf("--remove [备份文件]          删除指定备份\n");
                printf("--load [备份文件]            从指定备份恢复数据\n");
                printf("\n分别可以缩写成 -l -s -r -L\n");
            }
        } else if (str_cmp(argv[2], "--list") == 0 || str_cmp(argv[2], "-l") == 0) {
            bak_list();
        } else if (str_cmp(argv[2], "--save") == 0 || str_cmp(argv[2], "-s") == 0) {
            int rc = bak_create();
            if (rc == ERR_OK) {
                printf("备份生成完毕!\n");
            } else {
                printf("备份生成失败\n");
            }
        } else if (str_cmp(argv[2], "--remove") == 0 || str_cmp(argv[2], "-r") == 0) {
            if (argc < 4) {
                printf("缺少参数\n");
                printf("[备份文件]\n");
            } else {
                int rc = bak_remove(argv[3]);
                if (rc == ERR_NOT_FOUND) {
                    printf("备份不存在\n");
                } else if (rc == ERR_OK) {
                    printf("删除完毕!\n");
                } else {
                    printf("备份删除失败\n");
                }
            }
        } else if (str_cmp(argv[2], "--load") == 0 || str_cmp(argv[2], "-L") == 0) {
            if (argc < 4) {
                printf("缺少参数\n");
                printf("[备份文件]\n");
            } else {
                int rc = bak_load(argv[3]);
                if (rc == ERR_NOT_FOUND) {
                    printf("备份不存在\n");
                } else if (rc == ERR_OK) {
                    printf("恢复完毕!\n");
                } else {
                    printf("备份恢复失败\n");
                }
            }
        } else {
            printf("参数错误\n");
        }
    } else if (str_cmp(argv[1], "-u") == 0) {
        if (argc == 2) {
            printf("缺少参数, 输入--help查看帮助文档\n");
        } else if (str_cmp(argv[2], "--help") == 0) {
            if (argc != 3) {
                printf("参数错误\n");
            } else {
                printf("--setadmin [密码]                          设置为管理员\n");
                printf("--setkeeper [姓名] [仓库编号] [密码]       设置为仓库管理员\n");
                printf("--setauditor [姓名] [仓库编号] [密码]      设置为仓库审核员\n");
                printf("--setguest                                 设置为访客\n");
                printf("--getkeeper [姓名] [仓库编号]              查看仓库管理员密码\n");
                printf("--getauditor [姓名] [仓库编号]             查看仓库审核员密码\n");
                printf("--status                                   查看当前身份\n");
            }
        } else if (str_cmp(argv[2], "--status") == 0) {
            if (argc != 3) {
                printf("参数错误\n");
            } else {
                switch (user) {
                case USR_ADMIN:
                    printf("当前身份: 管理员\n");
                    break;
                case USR_KEEPER:
                    printf("当前身份: 仓库管理员\n");
                    break;
                case USR_AUDITOR:
                    printf("当前身份: 仓库审核员\n");
                    break;
                case USR_GUEST:
                    printf("当前身份: 访客\n");
                    break;
                default:
                    printf("当前身份: 访客\n");
                    break;
                }
            }
        } else if (str_cmp(argv[2], "--setadmin") == 0) {
            if (argc < 4) {
                printf("缺少参数\n");
                printf("[密码]\n");
            } else {
                char real_password[WMS_INPUT_CAP];
                user_encipher(real_password, "我要申请管理员进行登入,请给我adminkey");
                if (str_cmp(argv[3], real_password) == 0) {
                    user = USR_ADMIN;
                    user_login(warehouse_code);
                    printf("设定为管理员成功!\n");
                } else {
                    printf("密码错误\n");
                }
            }
        } else if (str_cmp(argv[2], "--setkeeper") == 0) {
            if (argc < 6) {
                printf("缺少参数\n");
                printf("[姓名] [仓库编号] [密码]\n");
            } else {
                char plaintext[WMS_INPUT_CAP];
                char real_password[WMS_INPUT_CAP];
                str_format(plaintext, WMS_INPUT_CAP, "申请仓库管理员进行登入,%s,%s", argv[3], argv[4]);
                user_encipher(real_password, plaintext);
                if (str_cmp(argv[5], real_password) == 0) {
                    user = USR_KEEPER;
                    if (user_login(argv[4]) == ERR_INVALID_ARG) {
                        user = USR_GUEST;
                        printf("仓库不存在!\n");
                    } else {
                        s_set_warehouse_code(argv[4]);
                        printf("设定为仓库管理员成功!\n");
                    }
                } else {
                    printf("密码错误\n");
                }
            }
        } else if (str_cmp(argv[2], "--setauditor") == 0) {
            if (argc < 6) {
                printf("缺少参数\n");
                printf("[姓名] [仓库编号] [密码]\n");
            } else {
                char plaintext[WMS_INPUT_CAP];
                char real_password[WMS_INPUT_CAP];
                str_format(plaintext, WMS_INPUT_CAP, "申请仓库审核员进行登入,%s,%s", argv[3], argv[4]);
                user_encipher(real_password, plaintext);
                if (str_cmp(argv[5], real_password) == 0) {
                    user = USR_AUDITOR;
                    if (user_login(argv[4]) == ERR_INVALID_ARG) {
                        user = USR_GUEST;
                        printf("仓库不存在!\n");
                    } else {
                        s_set_warehouse_code(argv[4]);
                        printf("设定为仓库审核员成功!\n");
                    }
                } else {
                    printf("密码错误\n");
                }
            }
        } else if (str_cmp(argv[2], "--setguest") == 0) {
            user = USR_GUEST;
            user_login(NULL);
            printf("设定为访客成功!\n");
        } else if (str_cmp(argv[2], "--getkeeper") == 0) {
            if (user != USR_ADMIN) {
                printf("权限不足\n");
                return;
            }
            if (argc < 5) {
                printf("缺少参数\n");
                printf("[姓名] [仓库编号]\n");
            } else {
                char plaintext[WMS_INPUT_CAP];
                char real_password[WMS_INPUT_CAP];
                str_format(plaintext, WMS_INPUT_CAP, "申请仓库管理员进行登入,%s,%s", argv[3], argv[4]);
                user_encipher(real_password, plaintext);
                printf("密码为:\n%s\n", real_password);
            }
        } else if (str_cmp(argv[2], "--getauditor") == 0) {
            if (user != USR_ADMIN) {
                printf("权限不足\n");
                return;
            }
            if (argc < 5) {
                printf("缺少参数\n");
                printf("[姓名] [仓库编号]\n");
            } else {
                char plaintext[WMS_INPUT_CAP];
                char real_password[WMS_INPUT_CAP];
                str_format(plaintext, WMS_INPUT_CAP, "申请仓库审核员进行登入,%s,%s", argv[3], argv[4]);
                user_encipher(real_password, plaintext);
                printf("密码为:\n%s\n", real_password);
            }
        } else {
            printf("参数错误\n");
        }
    } else if (str_cmp(argv[1], "-ib") == 0) {
        if (argc == 2) {
            printf("缺少参数, 输入--help查看帮助文档\n");
        } else if (str_cmp(argv[2], "--help") == 0) {
            if (argc != 3) {
                printf("参数错误\n");
            } else {
                printf("--list                      列出入库记录\n");
                printf("--add                       添加入库记录\n");
                printf("--remove                    删除入库记录\n");
                printf("--change                    更改入库记录\n");
                printf("--check [订单编号...]       审核入库记录(通过后增加库存)\n");
                printf("\n分别可以缩写成 -l -a -r -c -C\n");
            }
        } else if (str_cmp(argv[2], "--list") == 0 || str_cmp(argv[2], "-l") == 0) {
            if (!s_is_staff()) {
                printf("权限不足\n");
                return;
            }
            if (argc < 4) {
                printf("缺少参数\n");
                printf("-a           查看全部入库记录\n");
                printf("-s [关键字]  查看含关键词的入库记录\n");
            } else if (str_cmp(argv[3], "-a") == 0) {
                ib_list(warehouse_code);
            } else if (str_cmp(argv[3], "-s") == 0) {
                if (argc < 5) {
                    printf("缺少参数\n");
                    printf("-s [关键字]  查看含关键词的入库记录\n");
                } else {
                    ib_search(argv[4], warehouse_code);
                }
            } else {
                printf("参数错误\n");
                printf("-a           查看全部入库记录\n");
                printf("-s [关键字]  查看含关键词的入库记录\n");
            }
        } else if (str_cmp(argv[2], "--add") == 0 || str_cmp(argv[2], "-a") == 0) {
            InboundNote ib_note;
            int need_argc = (warehouse_code == NULL) ? 12 : 11;
            if (argc < need_argc) {
                printf("缺少参数\n");
                printf("[订单编号] [订单日期] [供应商名称] [货物名称] [货物规格] [货物数量] [货物价格] [入库审查员]");
                if (warehouse_code == NULL) {
                    printf(" [仓库编号]");
                }
                printf("\n");
            } else if (ib_search_code(argv[3], warehouse_code) >= 0) {
                printf("订单已存在\n");
            } else if (date_parse(argv[4], &ib_note.date) != ERR_OK) {
                printf("参数错误: 日期格式错误\n");
            } else if (!num_is_int(argv[8])) {
                printf("参数错误: 数量非数字\n");
            } else if (!num_is_int(argv[9])) {
                printf("参数错误: 价格非数字\n");
            } else if (warehouse_code == NULL && wh_search_code(argv[11]) < 0) {
                printf("仓库不存在\n");
            } else {
                str_copy(ib_note.code, argv[3], 0, -1);
                str_copy(ib_note.supplier, argv[5], 0, -1);
                str_copy(ib_note.goods.name, argv[6], 0, -1);
                str_copy(ib_note.goods.specification, argv[7], 0, -1);
                num_parse_int(argv[8], &ib_note.goods.quantity);
                num_parse_int(argv[9], &ib_note.goods.price);
                str_copy(ib_note.manager, argv[10], 0, -1);
                if (warehouse_code == NULL) {
                    str_copy(ib_note.warehouse_code, argv[11], 0, -1);
                } else {
                    str_copy(ib_note.warehouse_code, warehouse_code, 0, -1);
                }
                ib_note.is_checked = 0;
                if (ib_create(&ib_note, warehouse_code) != ERR_OK) {
                    printf("录入失败\n");
                    return;
                }
                printf("录入完毕!\n");
                int add_row = ib_search_code(ib_note.code, warehouse_code);
                if (add_row >= 0) {
                    ib_find(add_row, warehouse_code);
                }
            }
        } else if (str_cmp(argv[2], "--remove") == 0 || str_cmp(argv[2], "-r") == 0) {
            if (!s_is_staff()) {
                printf("权限不足\n");
                return;
            }
            if (argc < 4) {
                printf("缺少参数\n");
                printf("[订单编号]\n");
            } else {
                int row = ib_search_code(argv[3], warehouse_code);
                if (row < 0) {
                    printf("入库订单不存在\n");
                } else {
                    ib_remove(row, warehouse_code);
                    printf("删除完毕!\n");
                }
            }
        } else if (str_cmp(argv[2], "--change") == 0 || str_cmp(argv[2], "-c") == 0) {
            if (!s_is_staff()) {
                printf("权限不足\n");
                return;
            }
            if (argc < 4) {
                printf("缺少参数\n");
                printf("第一个参数:[订单编号]\n");
                printf("后面每两个参数为一组:\n");
                printf("[-字段名] [新值]\n");
                printf("字段名可选: -date -supplier -name -specification -quantity -price -manager -warehouse\n");
            } else if ((argc - 4) % 2 != 0) {
                printf("缺少参数\n");
                printf("字段 %s 缺少新值\n", argv[argc - 1]);
                printf("字段名可选: -date -supplier -name -specification -quantity -price -manager -warehouse\n");
            } else {
                int row = ib_search_code(argv[3], warehouse_code);
                if (row < 0) {
                    printf("入库订单不存在\n");
                } else {
                    Table *p_table = (Table*)malloc(sizeof(Table));
                    InboundNote ib_note;
                    int valid = 1;
                    if (p_table == NULL) {
                        printf("更改失败\n");
                        return;
                    }
                    if (csv_load(p_table, WMS_IBFILE_PATH) != ERR_OK) {
                        csv_free(&p_table);
                        printf("更改失败\n");
                        return;
                    }
                    str_copy(ib_note.code, p_table->td[row][IB_CODE], 0, -1);
                    date_parse(p_table->td[row][IB_DATE], &ib_note.date);
                    str_copy(ib_note.supplier, p_table->td[row][IB_SUPPLIER], 0, -1);
                    str_copy(ib_note.goods.name, p_table->td[row][IB_NAME], 0, -1);
                    str_copy(ib_note.goods.specification, p_table->td[row][IB_SPECIFICATION], 0, -1);
                    num_parse_int(p_table->td[row][IB_QUANTITY], &ib_note.goods.quantity);
                    num_parse_int(p_table->td[row][IB_PRICE], &ib_note.goods.price);
                    str_copy(ib_note.manager, p_table->td[row][IB_MANAGER], 0, -1);
                    str_copy(ib_note.warehouse_code, p_table->td[row][IB_WAREHOUSE_CODE], 0, -1);
                    ib_note.is_checked = str_cmp(p_table->td[row][IB_IS_CHECKED], "是") == 0 ? 1 : 0;
                    csv_free(&p_table);
                    for (int i = 4; i + 1 < argc; i += 2) {
                        if (str_cmp(argv[i], "-date") == 0) {
                            if (date_parse(argv[i + 1], &ib_note.date) != ERR_OK) {
                                printf("参数错误: 日期格式错误\n");
                                valid = 0;
                                break;
                            }
                        } else if (str_cmp(argv[i], "-supplier") == 0) {
                            str_copy(ib_note.supplier, argv[i + 1], 0, -1);
                        } else if (str_cmp(argv[i], "-name") == 0) {
                            str_copy(ib_note.goods.name, argv[i + 1], 0, -1);
                        } else if (str_cmp(argv[i], "-specification") == 0) {
                            str_copy(ib_note.goods.specification, argv[i + 1], 0, -1);
                        } else if (str_cmp(argv[i], "-quantity") == 0) {
                            if (!num_is_int(argv[i + 1])) {
                                printf("参数错误: 数量非数字\n");
                                valid = 0;
                                break;
                            }
                            num_parse_int(argv[i + 1], &ib_note.goods.quantity);
                        } else if (str_cmp(argv[i], "-price") == 0) {
                            if (!num_is_int(argv[i + 1])) {
                                printf("参数错误: 价格非数字\n");
                                valid = 0;
                                break;
                            }
                            num_parse_int(argv[i + 1], &ib_note.goods.price);
                        } else if (str_cmp(argv[i], "-manager") == 0) {
                            str_copy(ib_note.manager, argv[i + 1], 0, -1);
                        } else if (str_cmp(argv[i], "-warehouse") == 0) {
                            if (wh_search_code(argv[i + 1]) < 0) {
                                printf("参数错误: 仓库不存在\n");
                                valid = 0;
                                break;
                            }
                            str_copy(ib_note.warehouse_code, argv[i + 1], 0, -1);
                        } else {
                            printf("参数错误: 未知字段 %s\n", argv[i]);
                            valid = 0;
                            break;
                        }
                    }
                    if (valid) {
                        ib_update(row, &ib_note, warehouse_code);
                        printf("更改完毕!\n");
                        ib_find(row, warehouse_code);
                    }
                }
            }
        } else if (str_cmp(argv[2], "--check") == 0 || str_cmp(argv[2], "-C") == 0) {
            if (!s_is_staff()) {
                printf("权限不足\n");
                return;
            }
            if (argc < 4) {
                printf("缺少参数\n");
                printf("[订单编号1] [订单编号2] ...\n");
            } else {
                for (int i = 3; i < argc; i++) {
                    int row = ib_search_code(argv[i], warehouse_code);
                    if (row < 0) {
                        printf("入库订单 %s 审核失败(不存在或不在当前仓库)\n", argv[i]);
                    } else {
                        int rc = ib_check(row, warehouse_code);
                        if (rc == ERR_OK) {
                            printf("入库订单 %s 审核成功\n", argv[i]);
                        } else if (rc == ERR_BAD_STATE) {
                            printf("入库订单 %s 审核失败(该订单已审核)\n", argv[i]);
                        } else if (rc == ERR_NOT_FOUND) {
                            printf("入库订单 %s 审核失败(库存中无对应商品)\n", argv[i]);
                        } else {
                            printf("入库订单 %s 审核失败\n", argv[i]);
                        }
                    }
                }
            }
        } else {
            printf("参数错误\n");
        }
    } else if (str_cmp(argv[1], "-ob") == 0) {
        if (argc == 2) {
            printf("缺少参数, 输入--help查看帮助文档\n");
        } else if (str_cmp(argv[2], "--help") == 0) {
            if (argc != 3) {
                printf("参数错误\n");
            } else {
                printf("--list                      列出出库记录\n");
                printf("--add                       添加出库记录\n");
                printf("--remove                    删除出库记录\n");
                printf("--change                    更改出库记录\n");
                printf("--check [订单编号...]       审核出库记录(通过后扣减库存)\n");
                printf("\n分别可以缩写成 -l -a -r -c -C\n");
            }
        } else if (str_cmp(argv[2], "--list") == 0 || str_cmp(argv[2], "-l") == 0) {
            if (!s_is_staff()) {
                printf("权限不足\n");
                return;
            }
            if (argc < 4) {
                printf("缺少参数\n");
                printf("-a           查看全部出库记录\n");
                printf("-s [关键字]  查看含关键词的出库记录\n");
            } else if (str_cmp(argv[3], "-a") == 0) {
                ob_list(warehouse_code);
            } else if (str_cmp(argv[3], "-s") == 0) {
                if (argc < 5) {
                    printf("缺少参数\n");
                    printf("-s [关键字]  查看含关键词的出库记录\n");
                } else {
                    ob_search(argv[4], warehouse_code);
                }
            } else {
                printf("参数错误\n");
                printf("-a           查看全部出库记录\n");
                printf("-s [关键字]  查看含关键词的出库记录\n");
            }
        } else if (str_cmp(argv[2], "--add") == 0 || str_cmp(argv[2], "-a") == 0) {
            OutboundNote ob_note;
            int need_argc = (warehouse_code == NULL) ? 13 : 12;
            if (argc < need_argc) {
                printf("缺少参数\n");
                printf("[订单编号] [订单日期] [客户用户名] [货物名称] [货物规格] [货物数量] [货物价格] [出库审查员] [收货地址]");
                if (warehouse_code == NULL) {
                    printf(" [仓库编号]");
                }
                printf("\n");
            } else if (ob_search_code(argv[3], warehouse_code) >= 0) {
                printf("订单已存在\n");
            } else if (date_parse(argv[4], &ob_note.date) != ERR_OK) {
                printf("参数错误: 日期格式错误\n");
            } else if (!num_is_int(argv[8])) {
                printf("参数错误: 数量非数字\n");
            } else if (!num_is_int(argv[9])) {
                printf("参数错误: 价格非数字\n");
            } else if (warehouse_code == NULL && wh_search_code(argv[12]) < 0) {
                printf("仓库不存在\n");
            } else {
                str_copy(ob_note.code, argv[3], 0, -1);
                str_copy(ob_note.customer, argv[5], 0, -1);
                str_copy(ob_note.goods.name, argv[6], 0, -1);
                str_copy(ob_note.goods.specification, argv[7], 0, -1);
                num_parse_int(argv[8], &ob_note.goods.quantity);
                num_parse_int(argv[9], &ob_note.goods.price);
                str_copy(ob_note.manager, argv[10], 0, -1);
                str_copy(ob_note.destination, argv[11], 0, -1);
                if (warehouse_code == NULL) {
                    str_copy(ob_note.warehouse_code, argv[12], 0, -1);
                } else {
                    str_copy(ob_note.warehouse_code, warehouse_code, 0, -1);
                }
                ob_note.is_checked = 0;
                if (ob_create(&ob_note, warehouse_code) != ERR_OK) {
                    printf("录入失败\n");
                    return;
                }
                printf("录入完毕!\n");
                int add_row = ob_search_code(ob_note.code, warehouse_code);
                if (add_row >= 0) {
                    ob_find(add_row, warehouse_code);
                }
            }
        } else if (str_cmp(argv[2], "--remove") == 0 || str_cmp(argv[2], "-r") == 0) {
            if (!s_is_staff()) {
                printf("权限不足\n");
                return;
            }
            if (argc < 4) {
                printf("缺少参数\n");
                printf("[订单编号]\n");
            } else {
                int row = ob_search_code(argv[3], warehouse_code);
                if (row < 0) {
                    printf("出库订单不存在\n");
                } else {
                    ob_remove(row, warehouse_code);
                    printf("删除完毕!\n");
                }
            }
        } else if (str_cmp(argv[2], "--change") == 0 || str_cmp(argv[2], "-c") == 0) {
            if (!s_is_staff()) {
                printf("权限不足\n");
                return;
            }
            if (argc < 4) {
                printf("缺少参数\n");
                printf("第一个参数:[订单编号]\n");
                printf("后面每两个参数为一组:\n");
                printf("[-字段名] [新值]\n");
                printf("字段名可选: -date -customer -name -specification -quantity -price -manager -destination -warehouse\n");
            } else if ((argc - 4) % 2 != 0) {
                printf("缺少参数\n");
                printf("字段 %s 缺少新值\n", argv[argc - 1]);
                printf("字段名可选: -date -customer -name -specification -quantity -price -manager -destination -warehouse\n");
            } else {
                int row = ob_search_code(argv[3], warehouse_code);
                if (row < 0) {
                    printf("出库订单不存在\n");
                } else {
                    Table *p_table = (Table*)malloc(sizeof(Table));
                    OutboundNote ob_note;
                    int valid = 1;
                    if (p_table == NULL) {
                        printf("更改失败\n");
                        return;
                    }
                    if (csv_load(p_table, WMS_OBFILE_PATH) != ERR_OK) {
                        csv_free(&p_table);
                        printf("更改失败\n");
                        return;
                    }
                    str_copy(ob_note.code, p_table->td[row][OB_CODE], 0, -1);
                    date_parse(p_table->td[row][OB_DATE], &ob_note.date);
                    str_copy(ob_note.customer, p_table->td[row][OB_CUSTOMER], 0, -1);
                    str_copy(ob_note.goods.name, p_table->td[row][OB_NAME], 0, -1);
                    str_copy(ob_note.goods.specification, p_table->td[row][OB_SPECIFICATION], 0, -1);
                    num_parse_int(p_table->td[row][OB_QUANTITY], &ob_note.goods.quantity);
                    num_parse_int(p_table->td[row][OB_PRICE], &ob_note.goods.price);
                    str_copy(ob_note.manager, p_table->td[row][OB_MANAGER], 0, -1);
                    str_copy(ob_note.destination, p_table->td[row][OB_DESTINATION], 0, -1);
                    str_copy(ob_note.warehouse_code, p_table->td[row][OB_WAREHOUSE_CODE], 0, -1);
                    ob_note.is_checked = str_cmp(p_table->td[row][OB_IS_CHECKED], "是") == 0 ? 1 : 0;
                    csv_free(&p_table);
                    for (int i = 4; i + 1 < argc; i += 2) {
                        if (str_cmp(argv[i], "-date") == 0) {
                            if (date_parse(argv[i + 1], &ob_note.date) != ERR_OK) {
                                printf("参数错误: 日期格式错误\n");
                                valid = 0;
                                break;
                            }
                        } else if (str_cmp(argv[i], "-customer") == 0) {
                            str_copy(ob_note.customer, argv[i + 1], 0, -1);
                        } else if (str_cmp(argv[i], "-name") == 0) {
                            str_copy(ob_note.goods.name, argv[i + 1], 0, -1);
                        } else if (str_cmp(argv[i], "-specification") == 0) {
                            str_copy(ob_note.goods.specification, argv[i + 1], 0, -1);
                        } else if (str_cmp(argv[i], "-quantity") == 0) {
                            if (!num_is_int(argv[i + 1])) {
                                printf("参数错误: 数量非数字\n");
                                valid = 0;
                                break;
                            }
                            num_parse_int(argv[i + 1], &ob_note.goods.quantity);
                        } else if (str_cmp(argv[i], "-price") == 0) {
                            if (!num_is_int(argv[i + 1])) {
                                printf("参数错误: 价格非数字\n");
                                valid = 0;
                                break;
                            }
                            num_parse_int(argv[i + 1], &ob_note.goods.price);
                        } else if (str_cmp(argv[i], "-manager") == 0) {
                            str_copy(ob_note.manager, argv[i + 1], 0, -1);
                        } else if (str_cmp(argv[i], "-destination") == 0) {
                            str_copy(ob_note.destination, argv[i + 1], 0, -1);
                        } else if (str_cmp(argv[i], "-warehouse") == 0) {
                            if (wh_search_code(argv[i + 1]) < 0) {
                                printf("参数错误: 仓库不存在\n");
                                valid = 0;
                                break;
                            }
                            str_copy(ob_note.warehouse_code, argv[i + 1], 0, -1);
                        } else {
                            printf("参数错误: 未知字段 %s\n", argv[i]);
                            valid = 0;
                            break;
                        }
                    }
                    if (valid) {
                        ob_update(row, &ob_note, warehouse_code);
                        printf("更改完毕!\n");
                        ob_find(row, warehouse_code);
                    }
                }
            }
        } else if (str_cmp(argv[2], "--check") == 0 || str_cmp(argv[2], "-C") == 0) {
            if (!s_is_staff()) {
                printf("权限不足\n");
                return;
            }
            if (argc < 4) {
                printf("缺少参数\n");
                printf("[订单编号1] [订单编号2] ...\n");
            } else {
                for (int i = 3; i < argc; i++) {
                    int row = ob_search_code(argv[i], warehouse_code);
                    if (row < 0) {
                        printf("出库订单 %s 审核失败(不存在或不在当前仓库)\n", argv[i]);
                    } else {
                        int rc = ob_check(row, warehouse_code);
                        if (rc == ERR_OK) {
                            printf("出库订单 %s 审核成功\n", argv[i]);
                        } else if (rc == ERR_BAD_STATE) {
                            printf("出库订单 %s 审核失败(该订单已审核)\n", argv[i]);
                        } else if (rc == ERR_NOT_FOUND) {
                            printf("出库订单 %s 审核失败(库存中无对应商品)\n", argv[i]);
                        } else if (rc == ERR_STOCK_SHORT) {
                            printf("出库订单 %s 审核失败(库存不足)\n", argv[i]);
                        } else {
                            printf("出库订单 %s 审核失败\n", argv[i]);
                        }
                    }
                }
            }
        } else {
            printf("参数错误\n");
        }
    } else if (str_cmp(argv[1], "-s") == 0) {
        if (!s_is_staff()) {
            printf("权限不足\n");
            return;
        }
        if (argc == 2) {
            printf("缺少参数, 输入--help查看帮助文档\n");
        } else if (str_cmp(argv[2], "--help") == 0) {
            if (argc != 3) {
                printf("参数错误\n");
            } else {
                printf("--list                      列出库存信息\n");
                printf("--add                       添加库存商品\n");
                printf("--remove                    删除库存商品\n");
                printf("--change                    更改库存商品信息\n");
                printf("--check                     核对库存信息\n");
                printf("--shelf                     商品上架/下架\n");
                printf("\n分别可以缩写成 -l -a -r -c -C -s\n");
            }
        } else if (warehouse_code == NULL) {
            printf("请先设置当前仓库, 可使用 -wh --nowcode [仓库编码] 设置\n");
        } else if (str_cmp(argv[2], "--list") == 0 || str_cmp(argv[2], "-l") == 0) {
            if (argc < 4) {
                printf("缺少参数\n");
                printf("-a           查看全部商品\n");
                printf("-s [关键字]  查看含关键词的商品\n");
                printf("-e           查看超上下限的预警商品\n");
            } else if (str_cmp(argv[3], "-a") == 0) {
                st_list(warehouse_code);
            } else if (str_cmp(argv[3], "-s") == 0) {
                if (argc < 5) {
                    printf("缺少参数\n");
                    printf("-s [关键字]  查看含关键词的商品\n");
                } else {
                    st_search(argv[4], warehouse_code);
                }
            } else if (str_cmp(argv[3], "-e") == 0) {
                st_warn(warehouse_code);
            } else {
                printf("参数错误\n");
                printf("-a           查看全部商品\n");
                printf("-s [关键字]  查看含关键词的商品\n");
                printf("-e           查看超上下限的预警商品\n");
            }
        } else if (str_cmp(argv[2], "--add") == 0 || str_cmp(argv[2], "-a") == 0) {
            if (!s_is_admin_or_keeper()) {
                printf("权限不足\n");
                return;
            }
            StockItem stock;
            if (argc < 12) {
                printf("缺少参数\n");
                printf("[商品编号] [商品名称] [商品规格] [商品数量] [预警下限] [预警上限] [商品成本] [商品单价] [商品位置]\n");
            } else if (st_search_code(argv[3], warehouse_code) >= 0) {
                printf("商品已存在\n");
            } else if (!num_is_int(argv[6])) {
                printf("参数错误: 数量非数字\n");
            } else if (!num_is_int(argv[7])) {
                printf("参数错误: 预警下限非数字\n");
            } else if (!num_is_int(argv[8])) {
                printf("参数错误: 预警上限非数字\n");
            } else if (!num_is_int(argv[9])) {
                printf("参数错误: 成本非数字\n");
            } else if (!num_is_int(argv[10])) {
                printf("参数错误: 单价非数字\n");
            } else {
                str_copy(stock.code, argv[3], 0, -1);
                str_copy(stock.name, argv[4], 0, -1);
                str_copy(stock.specification, argv[5], 0, -1);
                num_parse_int(argv[6], &stock.quantity);
                num_parse_int(argv[7], &stock.low_limit);
                num_parse_int(argv[8], &stock.high_limit);
                num_parse_int(argv[9], &stock.purchase_price);
                num_parse_int(argv[10], &stock.selling_price);
                str_copy(stock.location, argv[11], 0, -1);
                stock.is_shelved = 0;
                if (st_add(&stock, warehouse_code) != ERR_OK) {
                    printf("录入失败\n");
                    return;
                }
                printf("录入完毕!\n");
                int add_row = st_search_code(stock.code, warehouse_code);
                if (add_row >= 0) {
                    st_find(add_row, warehouse_code);
                }
            }
        } else if (str_cmp(argv[2], "--remove") == 0 || str_cmp(argv[2], "-r") == 0) {
            if (!s_is_admin_or_keeper()) {
                printf("权限不足\n");
                return;
            }
            if (argc < 4) {
                printf("缺少参数\n");
                printf("[商品编号]\n");
            } else {
                int row = st_search_code(argv[3], warehouse_code);
                if (row < 0) {
                    printf("商品不存在\n");
                } else {
                    st_remove(row, warehouse_code);
                    printf("删除完毕!\n");
                }
            }
        } else if (str_cmp(argv[2], "--change") == 0 || str_cmp(argv[2], "-c") == 0) {
            if (!s_is_admin_or_keeper()) {
                printf("权限不足\n");
                return;
            }
            if (argc < 4) {
                printf("缺少参数\n");
                printf("第一个参数:[商品编号]\n");
                printf("后面每两个参数为一组:\n");
                printf("[-字段名] [新值]\n");
                printf("字段名可选: -name -specification -quantity -low_limit -high_limit -purchase_price -selling_price -location\n");
            } else if ((argc - 4) % 2 != 0) {
                printf("缺少参数\n");
                printf("字段 %s 缺少新值\n", argv[argc - 1]);
                printf("字段名可选: -name -specification -quantity -low_limit -high_limit -purchase_price -selling_price -location\n");
            } else {
                int row = st_search_code(argv[3], warehouse_code);
                if (row < 0) {
                    printf("商品不存在\n");
                } else {
                    Table *p_table = (Table*)malloc(sizeof(Table));
                    StockItem stock;
                    int valid = 1;
                    if (p_table == NULL) {
                        printf("更改失败\n");
                        return;
                    }
                    if (csv_load(p_table, WMS_SIFILE_PATH) != ERR_OK) {
                        csv_free(&p_table);
                        printf("更改失败\n");
                        return;
                    }
                    str_copy(stock.code, p_table->td[row][ST_CODE], 0, -1);
                    str_copy(stock.name, p_table->td[row][ST_NAME], 0, -1);
                    str_copy(stock.specification, p_table->td[row][ST_SPECIFICATION], 0, -1);
                    num_parse_int(p_table->td[row][ST_QUANTITY], &stock.quantity);
                    num_parse_int(p_table->td[row][ST_LOW_LIMIT], &stock.low_limit);
                    num_parse_int(p_table->td[row][ST_HIGH_LIMIT], &stock.high_limit);
                    num_parse_int(p_table->td[row][ST_PURCHASE_PRICE], &stock.purchase_price);
                    num_parse_int(p_table->td[row][ST_SELLING_PRICE], &stock.selling_price);
                    str_copy(stock.warehouse_code, p_table->td[row][ST_WAREHOUSE_CODE], 0, -1);
                    str_copy(stock.location, p_table->td[row][ST_LOCATION], 0, -1);
                    num_parse_int(p_table->td[row][ST_IS_SHELVED], &stock.is_shelved);
                    csv_free(&p_table);
                    for (int i = 4; i + 1 < argc; i += 2) {
                        if (str_cmp(argv[i], "-name") == 0) {
                            str_copy(stock.name, argv[i + 1], 0, -1);
                        } else if (str_cmp(argv[i], "-specification") == 0) {
                            str_copy(stock.specification, argv[i + 1], 0, -1);
                        } else if (str_cmp(argv[i], "-quantity") == 0) {
                            if (!num_is_int(argv[i + 1])) {
                                printf("参数错误: 数量非数字\n");
                                valid = 0;
                                break;
                            }
                            num_parse_int(argv[i + 1], &stock.quantity);
                        } else if (str_cmp(argv[i], "-low_limit") == 0) {
                            if (!num_is_int(argv[i + 1])) {
                                printf("参数错误: 预警下限非数字\n");
                                valid = 0;
                                break;
                            }
                            num_parse_int(argv[i + 1], &stock.low_limit);
                        } else if (str_cmp(argv[i], "-high_limit") == 0) {
                            if (!num_is_int(argv[i + 1])) {
                                printf("参数错误: 预警上限非数字\n");
                                valid = 0;
                                break;
                            }
                            num_parse_int(argv[i + 1], &stock.high_limit);
                        } else if (str_cmp(argv[i], "-purchase_price") == 0) {
                            if (!num_is_int(argv[i + 1])) {
                                printf("参数错误: 成本非数字\n");
                                valid = 0;
                                break;
                            }
                            num_parse_int(argv[i + 1], &stock.purchase_price);
                        } else if (str_cmp(argv[i], "-selling_price") == 0) {
                            if (!num_is_int(argv[i + 1])) {
                                printf("参数错误: 单价非数字\n");
                                valid = 0;
                                break;
                            }
                            num_parse_int(argv[i + 1], &stock.selling_price);
                        } else if (str_cmp(argv[i], "-location") == 0) {
                            str_copy(stock.location, argv[i + 1], 0, -1);
                        } else {
                            printf("参数错误: 未知字段 %s\n", argv[i]);
                            valid = 0;
                            break;
                        }
                    }
                    if (valid) {
                        st_update(row, &stock, warehouse_code);
                        printf("更改完毕!\n");
                        st_find(row, warehouse_code);
                    }
                }
            }
        } else if (str_cmp(argv[2], "--check") == 0 || str_cmp(argv[2], "-C") == 0) {
            if (argc >= 4 && str_cmp(argv[3], "-c") == 0 && !s_is_admin_or_keeper()) {
                printf("权限不足\n");
                return;
            }
            if (argc < 4) {
                printf("缺少参数\n");
                printf("[文件路径]        核对库存信息\n");
                printf("-c [文件路径]     核对并修改库存信息\n");
            } else if (str_cmp(argv[3], "-c") == 0) {
                if (argc < 5) {
                    printf("缺少参数\n");
                    printf("--check [文件路径]        核对库存信息\n");
                    printf("--check -c [文件路径]     核对并修改库存信息\n");
                } else if (st_scan(argv[4], "temp/differ.csv", warehouse_code) != ERR_OK) {
                    printf("读取文件失败\n");
                } else if (st_adjust("temp/differ.csv", warehouse_code) != ERR_OK) {
                    printf("更新失败\n");
                } else {
                    printf("\n核对并更新完毕!\n");
                }
            } else if (argc != 4) {
                printf("参数错误\n");
                printf("--check [文件路径]        核对库存信息\n");
                printf("--check -c [文件路径]     核对并修改库存信息\n");
            } else if (st_scan(argv[3], "temp/differ.csv", warehouse_code) != ERR_OK) {
                printf("核对失败\n");
            } else {
                printf("\n核对完毕, 差异已保存至 temp/differ.csv\n");
            }
        } else if (str_cmp(argv[2], "--shelf") == 0 || str_cmp(argv[2], "-s") == 0) {
            if (!s_is_admin_or_keeper()) {
                printf("权限不足\n");
                return;
            }
            if (argc < 5) {
                printf("缺少参数\n");
                printf("--on [商品编号1] [商品编号2] ...   上架商品\n");
                printf("--off [商品编号1] [商品编号2] ...  下架商品\n");
            } else if (str_cmp(argv[3], "--on") == 0 || str_cmp(argv[3], "--off") == 0) {
                int shelf_state = (str_cmp(argv[3], "--on") == 0) ? 1 : 0;
                const char *shelf_action = (shelf_state == 1) ? "上架" : "下架";
                for (int i = 4; i < argc; i++) {
                    int row = st_search_code(argv[i], warehouse_code);
                    StockItem stock;
                    stock.is_shelved = shelf_state;
                    if (row < 0) {
                        printf("商品 %s %s失败(不存在或不在当前仓库)\n", argv[i], shelf_action);
                    } else if (st_update_shelved(row, &stock, warehouse_code) != ERR_OK) {
                        printf("商品 %s %s失败\n", argv[i], shelf_action);
                    } else {
                        printf("商品 %s %s成功\n", argv[i], shelf_action);
                    }
                }
            } else {
                printf("参数错误\n");
                printf("--on [商品编号1] [商品编号2] ...   上架商品\n");
                printf("--off [商品编号1] [商品编号2] ...  下架商品\n");
            }
        } else {
            printf("参数错误\n");
        }
    } else if (str_cmp(argv[1], "-rp") == 0) {
        if (!s_is_staff()) {
            printf("权限不足\n");
            return;
        }
        if (argc == 2) {
            printf("缺少参数, 输入--help查看帮助文档\n");
        } else if (str_cmp(argv[2], "--help") == 0) {
            if (argc != 3) {
                printf("参数错误\n");
            } else {
                printf("--stock                         库存报表\n");
                printf("--order [开始日期] [结束日期]   订单报表\n");
                printf("--goods [开始日期] [结束日期]   商品报表\n");
                printf("\n日期格式为 YYYY-MM-DD, 统计区间为闭区间, 统计范围均为当前仓库\n");
            }
        } else if (warehouse_code == NULL) {
            printf("请先设置当前仓库, 可使用 -wh --nowcode [仓库编码] 设置\n");
        } else if (str_cmp(argv[2], "--stock") == 0) {
            if (argc > 3) {
                printf("参数错误\n");
                printf("--stock                         库存报表\n");
            } else if (rp_print_stock(warehouse_code) != ERR_OK) {
                printf("报表生成失败\n");
            }
        } else if (str_cmp(argv[2], "--order") == 0 || str_cmp(argv[2], "--goods") == 0) {
            int is_goods = (str_cmp(argv[2], "--goods") == 0);
            const char *command = is_goods ? "--goods" : "--order";
            const char *report_name = is_goods ? "商品报表" : "订单报表";
            if (argc < 5) {
                printf("缺少参数\n");
                printf("%s [开始日期] [结束日期]  %s\n", command, report_name);
            } else if (argc > 5) {
                printf("参数错误\n");
                printf("%s [开始日期] [结束日期]  %s\n", command, report_name);
            } else {
                Date date_left;
                Date date_right;
                int rc = date_parse(argv[3], &date_left);
                if (rc == ERR_OK) {
                    rc = date_parse(argv[4], &date_right);
                }
                if (rc != ERR_OK) {
                    printf("参数错误: 日期格式错误(应为 YYYY-MM-DD)\n");
                } else if (date_left.year * 10000 + date_left.month * 100 + date_left.day >
                           date_right.year * 10000 + date_right.month * 100 + date_right.day) {
                    printf("参数错误: 开始日期晚于结束日期\n");
                } else if (is_goods) {
                    if (rp_print_goods(warehouse_code, date_left, date_right) != ERR_OK) {
                        printf("报表生成失败\n");
                    }
                } else if (rp_print_order(warehouse_code, date_left, date_right) != ERR_OK) {
                    printf("报表生成失败\n");
                }
            }
        } else {
            printf("参数错误\n");
        }
    } else {
        printf("参数错误\n");
    }
}

/**
 * @brief  显示提示语并从控制台读取一行输入，失败时打印错误并写日志。
 * @param[out] input   接收输入内容的缓冲
 * @param[in]  size    input 的容量（字节）
 * @param[in]  prompt  提示语
 * @return  无；读取失败时打印错误、记录日志并把 input 置为空串后直接返回
 * @note    封装 str_load，供菜单交互处反复调用；读取成功后原地裁剪首尾空白。
 */
void s_vision_input(char *input, int size, const char *prompt)
{
    int rc = str_load(input, size, prompt);
    if (rc != ERR_OK) {
        err_print(rc);
        log_save(__func__, __LINE__, rc, "str_load读入错误");
        if (input != NULL) {
            input[0] = '\0';
        }
        return;
    }
    rc = str_trim(input);
    if (rc != ERR_OK) {
        err_print(rc);
        log_save(__func__, __LINE__, rc, "str_trim错误");
    }
}

/**
 * @brief  把新的仓库编号复制到堆内存并替换全局当前仓库编号。
 * @param[in]  new_code  新的仓库编号；为 NULL 时记录日志后直接返回
 * @return  无；分配失败时记录日志并返回，原当前仓库保持不变
 * @note    调用方负责保证 new_code 对应的仓库已存在；旧编号在复制成功后释放。
 */
void s_set_warehouse_code(const char *new_code)
{
    if (new_code == NULL) {
        log_save(__func__, __LINE__, ERR_NULL_PTR, NULL);
        return;
    }
    char *new_warehouse_code = (char*)malloc(sizeof(char) * WMS_CODE_LEN);
    if (new_warehouse_code == NULL) {
        log_save(__func__, __LINE__, ERR_NO_MEM, NULL);
        return;
    }
    str_copy(new_warehouse_code, new_code, 0, -1);
    if (warehouse_code != NULL) {
        free(warehouse_code);
    }
    warehouse_code = new_warehouse_code;
}

// 用于自动判断是否要执行break
// 使用条件
// main函数中
// 如果执行break一定能跳出这一个功能并进入功能选择阶段
#define VISION_INPUT(input,break_flag,prompt) \
s_vision_input(input, sizeof(input), prompt);\
if (str_cmp(break_flag, input) == 0) {\
    break;\
}

/**
 * @brief  可视化界面主循环：按当前页面打印菜单、读取序号并切换页面。
 * @return  无；主菜单选择 0 时调用 exit(0) 结束进程
 * @note    按当前页面 current_page 区分主菜单与 7 个业务页面，各页均已接入实际分支：
 *          仓库信息页 1~6（查/搜/增/改/删/设定当前仓库）、库存页 1~10（查/搜/超限查询/
 *          增/改/删/核对/更新/上架/下架）、入库页 1~6（查/搜/增/改/删/审核未验收）、
 *          出库页 1~6（查/搜/增/改/删/审核申请）、报表页 1~3（库存/订单/商品报表）、
 *          用户与权限页 1~6（设置身份/查看密码）、数据与备份页 1~4（列表/恢复/保存/删除），
 *          各页 0 返回上一级。主菜单选 1（仓库信息）或 7（数据备份）仅管理员可进，选 2~5
 *          （库存/入库/出库/报表）限管理员、仓库管理员、仓库审核员，选 6（用户与权限）
 *          所有身份可进；库存页选 4~6、8~10（录入/修改/删除/更新/上下架）仅管理员与
 *          仓库管理员可执行；用户页选 5、6（查看仓库管理员/仓库审核员密码）仅管理员；
 *          其余身份打印"权限不足"后回到当前页面；库存页、报表页当前仓库为空时提示先
 *          设置当前仓库并回到主菜单。
 */
void s_vision_system(void)
{
    while(1) {
        system("cls");
        if (current_page == MAINPAGE) {
            menu_print_main(warehouse_code);
            char input[WMS_NAME_LEN];
            s_vision_input(input, sizeof(input), "\n请输入功能对应的序号:");
            int code;
            while (1) {
                int rc = num_parse_int(input, &code);
                if (rc == ERR_OK && code >= 0 && code <= 7) {
                    break;
                } else {
                    s_vision_input(input, sizeof(input), "\n输入非法, 请重新输入功能对应的序号:");
                    continue;
                }
            }
            if (((code == 1 || code == 7) && !s_is_admin()) ||
                ((code >= 2 && code <= 5) && !s_is_staff())) {
                printf("权限不足\n");
                system("pause");
                continue;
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
                current_page = INBOUNDPAGE;
                break;
            case 4:
                current_page = OUTBOUNDPAGE;
                break;
            case 5:
                current_page = REPORTPAGE;
                break;
            case 6:
                current_page = USERPAGE;
                break;
            case 7:
                current_page = BACKUPPAGE;
                break;
            default:
                break;
            }
        } else if (current_page == WAREHOUSEPAGE) {
            menu_print_warehouse(warehouse_code);
            char input[WMS_NAME_LEN];
            s_vision_input(input, sizeof(input), "\n请输入功能对应的序号:");
            int code;
            while (1) {
                int rc = num_parse_int(input, &code);
                if (rc == ERR_OK && code >= 0 && code <= 6) {
                    break;
                } else {
                    s_vision_input(input, sizeof(input), "\n输入非法, 请重新输入功能对应的序号:");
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
                s_vision_input(input, sizeof(input), "输入要筛选的关键字:");
                wh_search(input);
                system("pause");
                break;
            case 3:
                system("cls");
                printf("输入 <- 返回\n\n");
                VISION_INPUT(input,WMS_BACK,"请输入仓库编号:")
                while (1) {
                    if (wh_search_code(input) >= 0) {
                        s_vision_input(input, sizeof(input), "编号重复, 请重新输入仓库编号:");
                        continue;
                    } else {
                        str_copy(warehouse.code, input, 0, -1);
                        break;
                    }
                }
                VISION_INPUT(input,WMS_BACK,"请输入仓库名称:")
                str_copy(warehouse.name, input, 0, -1);
                VISION_INPUT(input,WMS_BACK,"请输入仓库位置:")
                str_copy(warehouse.location, input, 0, -1);
                VISION_INPUT(input,WMS_BACK,"请输入仓库面积:")
                while (1) {
                    if (!num_is_int(input)) {
                        s_vision_input(input, sizeof(input), "面积应该输入整数, 单位为平方米, 请重新输入仓库编号:");
                        continue;
                    } else {
                        num_parse_int(input, &warehouse.area);
                        break;
                    }
                }
                VISION_INPUT(input,WMS_BACK,"请输入仓库管理员:")
                str_copy(warehouse.manager, input, 0, -1);
                if (wh_add(&warehouse) == ERR_OK) {
                    printf("录入完毕!\n");
                    printf("\n录入后信息为如下:\n");
                    int add_row = wh_search_code(warehouse.code);
                    if (add_row >= 0) {
                        wh_find(add_row);
                    }
                } else {
                    printf("录入失败\n");
                }
                printf("\n");
                system("pause");
                break;
            case 4:
                system("cls");
                printf("输入 <- 返回\n\n");
                VISION_INPUT(input,WMS_BACK,"请输入仓库编号:")
                while (1) {
                    if (wh_search_code(input) == -1) {
                        printf("无此编号, 含此关键字有:\n\n");
                        wh_search(input);
                        printf("\n");
                        s_vision_input(input, sizeof(input), "请输入正确的仓库编号:");
                        continue;
                    } else {
                        printf("\n以下为 %s 编号的仓库\n", input);
                        wh_find(wh_search_code(input));
                        printf("\n");
                        str_copy(warehouse.code, input, 0, -1);
                        break;
                    }
                }
                VISION_INPUT(input,WMS_BACK,"请输入仓库名称:")
                str_copy(warehouse.name, input, 0, -1);
                VISION_INPUT(input,WMS_BACK,"请输入仓库位置:")
                str_copy(warehouse.location, input, 0, -1);
                VISION_INPUT(input,WMS_BACK,"请输入仓库面积:")
                while (1) {
                    if (!num_is_int(input)) {
                        s_vision_input(input, sizeof(input), "面积应该输入整数, 单位为平方米, 请重新输入仓库编号:");
                        continue;
                    } else {
                        num_parse_int(input, &warehouse.area);
                        break;
                    }
                }
                VISION_INPUT(input,WMS_BACK,"请输入仓库管理员:")
                str_copy(warehouse.manager, input, 0, -1);
                wh_update(wh_search_code(warehouse.code), &warehouse);
                printf("更改完毕!\n");
                printf("\n更改后信息为如下:\n");
                wh_find(wh_search_code(warehouse.code));
                printf("\n");
                system("pause");
                break;
            case 5:
                system("cls");
                s_vision_input(input, sizeof(input), "请输入要删除的仓库编号:");
                while (1) {
                    if (wh_search_code(input) < 0) {
                        printf("无此编号, 含此关键字有:\n\n");
                        wh_search(input);
                        printf("\n");
                        s_vision_input(input, sizeof(input), "请输入正确的仓库编号:");
                        continue;
                    } else {
                        printf("\n");
                        int remove_row = wh_search_code(input);
                        wh_find(remove_row);
                        s_vision_input(input, sizeof(input), "请确认删除信息(y / n):");
                        if (str_cmp(input, "y") == 0) {
                            wh_remove(remove_row);
                            printf("\n删除完毕!\n");
                            break;
                        } else {
                            printf("\n删除取消!\n");
                            break;
                        }
                    }
                }
                system("pause");
                break;
            case 6:
                system("cls");
                s_vision_input(input, sizeof(input), "请输入要设定的仓库编号:");
                while (1) {
                    if (wh_search_code(input) < 0) {
                        printf("无此编号, 含此关键字有:\n\n");
                        wh_search(input);
                        printf("\n");
                        s_vision_input(input, sizeof(input), "请输入正确的仓库编号:");
                        continue;
                    } else {
                        s_set_warehouse_code(input);
                        user_login(warehouse_code);
                        break;
                    }
                }
                printf("\n设定完毕!\n");
                system("pause");
                break;
            default:
                break;
            }
        } else if (current_page == STOCKPAGE) {
            if (menu_print_stock(warehouse_code) == ERR_BAD_STATE) {
                err_print_action(ERR_BAD_STATE, "请先前往仓库信息设置中设置当前仓库");
                system("pause");
                current_page = MAINPAGE;
                continue;
            }
            char input[WMS_NAME_LEN];
            s_vision_input(input, sizeof(input), "\n请输入功能对应的序号:");
            int code;
            while (1) {
                int rc = num_parse_int(input, &code);
                if (rc == ERR_OK && code >= 0 && code <= 10) {
                    break;
                } else {
                    s_vision_input(input, sizeof(input), "\n输入非法, 请重新输入功能对应的序号:");
                    continue;
                }
            }
            if ((code == 4 || code == 5 || code == 6 || code == 8 || code == 9 || code == 10) && !s_is_admin_or_keeper()) {
                printf("权限不足\n");
                system("pause");
                continue;
            }
            StockItem stock;
            switch (code) {
            case 0:
                current_page = MAINPAGE;
                break;
            case 1:
                system("cls");
                st_list(warehouse_code);
                system("pause");
                break;
            case 2:
                system("cls");
                s_vision_input(input, sizeof(input), "输入要筛选的关键字:");
                st_search(input, warehouse_code);
                system("pause");
                break;
            case 3:
                system("cls");
                st_warn(warehouse_code);
                system("pause");
                break;
            case 4:
                system("cls");
                printf("输入 <- 返回\n\n");
                VISION_INPUT(input, WMS_BACK, "请输入商品编号:")
                while (1) {
                    if (st_search_code(input, warehouse_code) >= 0) {
                        s_vision_input(input, sizeof(input), "编号重复, 请重新输入商品编号:");
                        continue;
                    } else {
                        str_copy(stock.code, input, 0, -1);
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入商品名称:")
                str_copy(stock.name, input, 0, -1);
                VISION_INPUT(input, WMS_BACK, "请输入商品规格:")
                str_copy(stock.specification, input, 0, -1);
                VISION_INPUT(input, WMS_BACK, "请输入商品数量:")
                while (1) {
                    if (!num_is_int(input)) {
                        s_vision_input(input, sizeof(input), "数量应该输入整数, 请重新输入商品数量:");
                        continue;
                    } else {
                        num_parse_int(input, &stock.quantity);
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入预警下限:")
                while (1) {
                    if (!num_is_int(input)) {
                        s_vision_input(input, sizeof(input), "预警下限应该输入整数, 请重新输入预警下限:");
                        continue;
                    } else {
                        num_parse_int(input, &stock.low_limit);
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入预警上限:")
                while (1) {
                    if (!num_is_int(input)) {
                        s_vision_input(input, sizeof(input), "预警上限应该输入整数, 请重新输入预警上限:");
                        continue;
                    } else {
                        num_parse_int(input, &stock.high_limit);
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入商品成本:")
                while (1) {
                    if (!num_is_int(input)) {
                        s_vision_input(input, sizeof(input), "商品成本应该输入整数, 请重新输入商品成本:");
                        continue;
                    } else {
                        num_parse_int(input, &stock.purchase_price);
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入商品单价:")
                while (1) {
                    if (!num_is_int(input)) {
                        s_vision_input(input, sizeof(input), "商品单价应该输入整数, 请重新输入商品单价:");
                        continue;
                    } else {
                        num_parse_int(input, &stock.selling_price);
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入商品在仓库中位置:")
                str_copy(stock.location, input, 0, -1);
                stock.is_shelved = 0;
                if (st_add(&stock, warehouse_code) == ERR_OK) {
                    printf("录入完毕!\n");
                    printf("\n录入后信息为如下:\n");
                    int add_row = st_search_code(stock.code, warehouse_code);
                    if (add_row >= 0) {
                        st_find(add_row, warehouse_code);
                    }
                } else {
                    printf("录入失败\n");
                }
                printf("\n");
                system("pause");
                break;
            case 5:
                system("cls");
                printf("输入 <- 返回\n\n");
                VISION_INPUT(input, WMS_BACK, "请输入商品编号:")
                while (1) {
                    if (st_search_code(input, warehouse_code) < 0) {
                        printf("无此编号, 含此关键字有:\n\n");
                        st_search(input, warehouse_code);
                        printf("\n");
                        s_vision_input(input, sizeof(input), "请输入正确的商品编号:");
                        continue;
                    } else {
                        printf("\n以下为 %s 编号的商品\n", input);
                        st_find(st_search_code(input, warehouse_code), warehouse_code);
                        printf("\n");
                        str_copy(stock.code, input, 0, -1);
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入商品名称:")
                str_copy(stock.name, input, 0, -1);
                VISION_INPUT(input, WMS_BACK, "请输入商品规格:")
                str_copy(stock.specification, input, 0, -1);
                VISION_INPUT(input, WMS_BACK, "请输入商品数量:")
                while (1) {
                    if (!num_is_int(input)) {
                        s_vision_input(input, sizeof(input), "数量应该输入整数, 请重新输入商品数量:");
                        continue;
                    } else {
                        num_parse_int(input, &stock.quantity);
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入预警下限:")
                while (1) {
                    if (!num_is_int(input)) {
                        s_vision_input(input, sizeof(input), "预警下限应该输入整数, 请重新输入预警下限:");
                        continue;
                    } else {
                        num_parse_int(input, &stock.low_limit);
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入预警上限:")
                while (1) {
                    if (!num_is_int(input)) {
                        s_vision_input(input, sizeof(input), "预警上限应该输入整数, 请重新输入预警上限:");
                        continue;
                    } else {
                        num_parse_int(input, &stock.high_limit);
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入商品成本:")
                while (1) {
                    if (!num_is_int(input)) {
                        s_vision_input(input, sizeof(input), "商品成本应该输入整数, 请重新输入商品成本:");
                        continue;
                    } else {
                        num_parse_int(input, &stock.purchase_price);
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入商品单价:")
                while (1) {
                    if (!num_is_int(input)) {
                        s_vision_input(input, sizeof(input), "商品单价应该输入整数, 请重新输入商品单价:");
                        continue;
                    } else {
                        num_parse_int(input, &stock.selling_price);
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入商品在仓库中位置:")
                str_copy(stock.location, input, 0, -1);
                stock.is_shelved = 0;
                st_update(st_search_code(stock.code, warehouse_code), &stock, warehouse_code);
                printf("更改完毕!\n");
                printf("\n更改后信息为如下:\n");
                st_find(st_search_code(stock.code, warehouse_code), warehouse_code);
                printf("\n");
                system("pause");
                break;
            case 6:
                system("cls");
                s_vision_input(input, sizeof(input), "请输入要删除的商品编号:");
                while (1) {
                    if (st_search_code(input, warehouse_code) < 0) {
                        printf("无此编号, 含此关键字有:\n\n");
                        st_search(input, warehouse_code);
                        printf("\n");
                        s_vision_input(input, sizeof(input), "请输入正确的商品编号:");
                        continue;
                    } else {
                        printf("\n");
                        int remove_row = st_search_code(input, warehouse_code);
                        st_find(remove_row, warehouse_code);
                        s_vision_input(input, sizeof(input), "请确认删除信息(y / n):");
                        if (str_cmp(input, "y") == 0) {
                            st_remove(remove_row, warehouse_code);
                            printf("\n删除完毕!\n");
                            break;
                        } else {
                            printf("\n删除取消!\n");
                            break;
                        }
                    }
                }
                system("pause");
                break;
            case 7:
                system("cls");
                printf("输入 <- 返回\n\n");
                VISION_INPUT(input, WMS_BACK, "请输入校验文件路径:")
                if (st_scan(input, "temp/differ.csv", warehouse_code) == ERR_OK) {
                    printf("\n核对完毕, 差异已保存至 temp/differ.csv\n");
                } else {
                    printf("\n核对失败\n");
                }
                system("pause");
                break;
            case 8:
                system("cls");
                printf("输入 <- 返回\n\n");
                VISION_INPUT(input, WMS_BACK, "请输入实际库存文件路径:")
                if (st_scan(input, "temp/differ.csv", warehouse_code) != ERR_OK) {
                    printf("\n读取文件失败\n");
                    system("pause");
                    break;
                }
                s_vision_input(input, sizeof(input), "请确认按实际数量更新当前仓库库存(y / n):");
                if (str_cmp(input, "y") == 0) {
                    if (st_adjust("temp/differ.csv", warehouse_code) == ERR_OK) {
                        printf("\n更新完毕!\n");
                    } else {
                        printf("\n更新失败\n");
                    }
                } else {
                    printf("\n更新取消!\n");
                }
                system("pause");
                break;
            case 9:
                system("cls");
                s_vision_input(input, sizeof(input), "请输入要上架的商品编号:");
                while (1) {
                    if (st_search_code(input, warehouse_code) < 0) {
                        printf("无此编号, 含此关键字有:\n\n");
                        st_search(input, warehouse_code);
                        printf("\n");
                        s_vision_input(input, sizeof(input), "请输入正确的商品编号:");
                        continue;
                    } else {
                        printf("\n");
                        int shelve_row = st_search_code(input, warehouse_code);
                        st_find(shelve_row, warehouse_code);
                        s_vision_input(input, sizeof(input), "请确认上架信息(y / n):");
                        if (str_cmp(input, "y") == 0) {
                            stock.is_shelved = 1;
                            st_update_shelved(shelve_row, &stock, warehouse_code);
                            printf("\n上架完毕!\n");
                            st_find(shelve_row, warehouse_code);
                            break;
                        } else {
                            printf("\n上架取消!\n");
                            break;
                        }
                    }
                }
                system("pause");
                break;
            case 10:
                system("cls");
                s_vision_input(input, sizeof(input), "请输入要下架的商品编号:");
                while (1) {
                    if (st_search_code(input, warehouse_code) < 0) {
                        printf("无此编号, 含此关键字有:\n\n");
                        st_search(input, warehouse_code);
                        printf("\n");
                        s_vision_input(input, sizeof(input), "请输入正确的商品编号:");
                        continue;
                    } else {
                        printf("\n");
                        int shelve_row = st_search_code(input, warehouse_code);
                        st_find(shelve_row, warehouse_code);
                        s_vision_input(input, sizeof(input), "请确认下架信息(y / n):");
                        if (str_cmp(input, "y") == 0) {
                            stock.is_shelved = 0;
                            st_update_shelved(shelve_row, &stock, warehouse_code);
                            printf("\n下架完毕!\n");
                            st_find(shelve_row, warehouse_code);
                            break;
                        } else {
                            printf("\n下架取消!\n");
                            break;
                        }
                    }
                }
                system("pause");
                break;
            default:
                break;
            }
        } else if (current_page == INBOUNDPAGE) {
            menu_print_inbound(warehouse_code);
            char input[WMS_NAME_LEN];
            s_vision_input(input, sizeof(input), "\n请输入功能对应的序号:");
            int code;
            while (1) {
                int rc = num_parse_int(input, &code);
                if (rc == ERR_OK && code >= 0 && code <= 6) {
                    break;
                } else {
                    s_vision_input(input, sizeof(input), "\n输入非法, 请重新输入功能对应的序号:");
                    continue;
                }
            }
            InboundNote ib_note;
            switch (code) {
            case 0:
                current_page = MAINPAGE;
                break;
            case 1:
                system("cls");
                ib_list(warehouse_code);
                system("pause");
                break;
            case 2:
                system("cls");
                s_vision_input(input, sizeof(input), "输入要筛选的关键字:");
                ib_search(input, warehouse_code);
                system("pause");
                break;
            case 3:
                system("cls");
                printf("输入 <- 返回\n\n");
                VISION_INPUT(input, WMS_BACK, "请输入入库订单编号:")
                while (1) {
                    if (ib_search_code(input, warehouse_code) >= 0) {
                        s_vision_input(input, sizeof(input), "编号重复, 请重新输入入库订单编号:");
                        continue;
                    } else {
                        str_copy(ib_note.code, input, 0, -1);
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入订单日期(YYYY-MM-DD):")
                while (1) {
                    if (date_parse(input, &ib_note.date) != ERR_OK) {
                        s_vision_input(input, sizeof(input), "日期格式错误, 请重新输入订单日期(YYYY-MM-DD):");
                        continue;
                    } else {
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入供应商名称:")
                str_copy(ib_note.supplier, input, 0, -1);
                VISION_INPUT(input, WMS_BACK, "请输入货物名称:")
                str_copy(ib_note.goods.name, input, 0, -1);
                VISION_INPUT(input, WMS_BACK, "请输入货物规格:")
                str_copy(ib_note.goods.specification, input, 0, -1);
                VISION_INPUT(input, WMS_BACK, "请输入货物数量:")
                while (1) {
                    if (!num_is_int(input)) {
                        s_vision_input(input, sizeof(input), "数量应该输入整数, 请重新输入货物数量:");
                        continue;
                    } else {
                        num_parse_int(input, &ib_note.goods.quantity);
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入货物价格:")
                while (1) {
                    if (!num_is_int(input)) {
                        s_vision_input(input, sizeof(input), "价格应该输入整数, 请重新输入货物价格:");
                        continue;
                    } else {
                        num_parse_int(input, &ib_note.goods.price);
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入入库审查员:")
                str_copy(ib_note.manager, input, 0, -1);
                if (warehouse_code == NULL) {
                    VISION_INPUT(input, WMS_BACK, "请输入入库仓库编号:")
                    while (1) {
                        if (wh_search_code(input) < 0) {
                            printf("无此编号, 含此关键字有:\n\n");
                            wh_search(input);
                            printf("\n");
                            s_vision_input(input, sizeof(input), "仓库不存在, 请重新输入入库仓库编号:");
                            continue;
                        } else {
                            str_copy(ib_note.warehouse_code, input, 0, -1);
                            break;
                        }
                    }
                } else {
                    str_copy(ib_note.warehouse_code, warehouse_code, 0, -1);
                }
                ib_note.is_checked = 0;
                if (ib_create(&ib_note, warehouse_code) == ERR_OK) {
                    printf("录入完毕!\n");
                    printf("\n录入后信息为如下:\n");
                    int add_row = ib_search_code(ib_note.code, warehouse_code);
                    if (add_row >= 0) {
                        ib_find(add_row, warehouse_code);
                    }
                } else {
                    printf("录入失败\n");
                }
                printf("\n");
                system("pause");
                break;
            case 4:
                system("cls");
                printf("输入 <- 返回\n\n");
                VISION_INPUT(input, WMS_BACK, "请输入入库订单编号:")
                while (1) {
                    if (ib_search_code(input, warehouse_code) < 0) {
                        printf("无此编号, 含此关键字有:\n\n");
                        ib_search(input, warehouse_code);
                        printf("\n");
                        s_vision_input(input, sizeof(input), "请输入正确的入库订单编号:");
                        continue;
                    } else {
                        printf("\n以下为 %s 编号的入库记录\n", input);
                        ib_find(ib_search_code(input, warehouse_code), warehouse_code);
                        printf("\n");
                        str_copy(ib_note.code, input, 0, -1);
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入订单日期(YYYY-MM-DD):")
                while (1) {
                    if (date_parse(input, &ib_note.date) != ERR_OK) {
                        s_vision_input(input, sizeof(input), "日期格式错误, 请重新输入订单日期(YYYY-MM-DD):");
                        continue;
                    } else {
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入供应商名称:")
                str_copy(ib_note.supplier, input, 0, -1);
                VISION_INPUT(input, WMS_BACK, "请输入货物名称:")
                str_copy(ib_note.goods.name, input, 0, -1);
                VISION_INPUT(input, WMS_BACK, "请输入货物规格:")
                str_copy(ib_note.goods.specification, input, 0, -1);
                VISION_INPUT(input, WMS_BACK, "请输入货物数量:")
                while (1) {
                    if (!num_is_int(input)) {
                        s_vision_input(input, sizeof(input), "数量应该输入整数, 请重新输入货物数量:");
                        continue;
                    } else {
                        num_parse_int(input, &ib_note.goods.quantity);
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入货物价格:")
                while (1) {
                    if (!num_is_int(input)) {
                        s_vision_input(input, sizeof(input), "价格应该输入整数, 请重新输入货物价格:");
                        continue;
                    } else {
                        num_parse_int(input, &ib_note.goods.price);
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入入库审查员:")
                str_copy(ib_note.manager, input, 0, -1);
                if (warehouse_code == NULL) {
                    VISION_INPUT(input, WMS_BACK, "请输入入库仓库编号:")
                    while (1) {
                        if (wh_search_code(input) < 0) {
                            printf("无此编号, 含此关键字有:\n\n");
                            wh_search(input);
                            printf("\n");
                            s_vision_input(input, sizeof(input), "仓库不存在, 请重新输入入库仓库编号:");
                            continue;
                        } else {
                            str_copy(ib_note.warehouse_code, input, 0, -1);
                            break;
                        }
                    }
                } else {
                    str_copy(ib_note.warehouse_code, warehouse_code, 0, -1);
                }
                ib_note.is_checked = 0; // 审批状态由 ib_update 保留原值
                ib_update(ib_search_code(ib_note.code, warehouse_code), &ib_note, warehouse_code);
                printf("更改完毕!\n");
                printf("\n更改后信息为如下:\n");
                ib_find(ib_search_code(ib_note.code, warehouse_code), warehouse_code);
                printf("\n");
                system("pause");
                break;
            case 5:
                system("cls");
                s_vision_input(input, sizeof(input), "请输入要删除的入库订单编号:");
                while (1) {
                    if (ib_search_code(input, warehouse_code) < 0) {
                        printf("无此编号, 含此关键字有:\n\n");
                        ib_search(input, warehouse_code);
                        printf("\n");
                        s_vision_input(input, sizeof(input), "请输入正确的入库订单编号:");
                        continue;
                    } else {
                        printf("\n");
                        int remove_row = ib_search_code(input, warehouse_code);
                        ib_find(remove_row, warehouse_code);
                        s_vision_input(input, sizeof(input), "请确认删除信息(y / n):");
                        if (str_cmp(input, "y") == 0) {
                            ib_remove(remove_row, warehouse_code);
                            printf("\n删除完毕!\n");
                            break;
                        } else {
                            printf("\n删除取消!\n");
                            break;
                        }
                    }
                }
                system("pause");
                break;
            case 6:
                system("cls");
                if (ib_list_unchecked(warehouse_code) == -1) {
                    system("pause");
                    break;
                }
                printf("\n输入 <- 返回\n\n");
                VISION_INPUT(input, WMS_BACK, "请输入要审核的入库订单编号:")
                {
                    int row = ib_search_code(input, warehouse_code);
                    if (row < 0) {
                        printf("无此编号\n");
                    } else {
                        int rc = ib_check(row, warehouse_code);
                        if (rc == ERR_OK) {
                            printf("\n审核通过!\n");
                            ib_find(row, warehouse_code);
                        } else if (rc == ERR_BAD_STATE) {
                            printf("\n审核失败: 该订单已审核\n");
                        } else if (rc == ERR_NOT_FOUND) {
                            printf("\n审核失败: 库存中无对应商品\n");
                        } else {
                            printf("\n审核失败\n");
                        }
                    }
                }
                system("pause");
                break;
            default:
                break;
            }
        } else if (current_page == OUTBOUNDPAGE) {
            menu_print_outbound(warehouse_code);
            char input[WMS_NAME_LEN];
            s_vision_input(input, sizeof(input), "\n请输入功能对应的序号:");
            int code;
            while (1) {
                int rc = num_parse_int(input, &code);
                if (rc == ERR_OK && code >= 0 && code <= 6) {
                    break;
                } else {
                    s_vision_input(input, sizeof(input), "\n输入非法, 请重新输入功能对应的序号:");
                    continue;
                }
            }
            OutboundNote ob_note;
            switch (code) {
            case 0:
                current_page = MAINPAGE;
                break;
            case 1:
                system("cls");
                ob_list(warehouse_code);
                system("pause");
                break;
            case 2:
                system("cls");
                s_vision_input(input, sizeof(input), "输入要筛选的关键字:");
                ob_search(input, warehouse_code);
                system("pause");
                break;
            case 3:
                system("cls");
                printf("输入 <- 返回\n\n");
                VISION_INPUT(input, WMS_BACK, "请输入出库订单编号:")
                while (1) {
                    if (ob_search_code(input, warehouse_code) >= 0) {
                        s_vision_input(input, sizeof(input), "编号重复, 请重新输入出库订单编号:");
                        continue;
                    } else {
                        str_copy(ob_note.code, input, 0, -1);
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入订单日期(YYYY-MM-DD):")
                while (1) {
                    if (date_parse(input, &ob_note.date) != ERR_OK) {
                        s_vision_input(input, sizeof(input), "日期格式错误, 请重新输入订单日期(YYYY-MM-DD):");
                        continue;
                    } else {
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入客户用户名:")
                str_copy(ob_note.customer, input, 0, -1);
                VISION_INPUT(input, WMS_BACK, "请输入货物名称:")
                str_copy(ob_note.goods.name, input, 0, -1);
                VISION_INPUT(input, WMS_BACK, "请输入货物规格:")
                str_copy(ob_note.goods.specification, input, 0, -1);
                VISION_INPUT(input, WMS_BACK, "请输入货物数量:")
                while (1) {
                    if (!num_is_int(input)) {
                        s_vision_input(input, sizeof(input), "数量应该输入整数, 请重新输入货物数量:");
                        continue;
                    } else {
                        num_parse_int(input, &ob_note.goods.quantity);
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入货物价格:")
                while (1) {
                    if (!num_is_int(input)) {
                        s_vision_input(input, sizeof(input), "价格应该输入整数, 请重新输入货物价格:");
                        continue;
                    } else {
                        num_parse_int(input, &ob_note.goods.price);
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入出库审查员:")
                str_copy(ob_note.manager, input, 0, -1);
                VISION_INPUT(input, WMS_BACK, "请输入收货地址:")
                str_copy(ob_note.destination, input, 0, -1);
                if (warehouse_code == NULL) {
                    VISION_INPUT(input, WMS_BACK, "请输入出库仓库编号:")
                    while (1) {
                        if (wh_search_code(input) < 0) {
                            printf("无此编号, 含此关键字有:\n\n");
                            wh_search(input);
                            printf("\n");
                            s_vision_input(input, sizeof(input), "仓库不存在, 请重新输入出库仓库编号:");
                            continue;
                        } else {
                            str_copy(ob_note.warehouse_code, input, 0, -1);
                            break;
                        }
                    }
                } else {
                    str_copy(ob_note.warehouse_code, warehouse_code, 0, -1);
                }
                ob_note.is_checked = 0;
                if (ob_create(&ob_note, warehouse_code) == ERR_OK) {
                    printf("录入完毕!\n");
                    printf("\n录入后信息为如下:\n");
                    int add_row = ob_search_code(ob_note.code, warehouse_code);
                    if (add_row >= 0) {
                        ob_find(add_row, warehouse_code);
                    }
                } else {
                    printf("录入失败\n");
                }
                printf("\n");
                system("pause");
                break;
            case 4:
                system("cls");
                printf("输入 <- 返回\n\n");
                VISION_INPUT(input, WMS_BACK, "请输入出库订单编号:")
                while (1) {
                    if (ob_search_code(input, warehouse_code) < 0) {
                        printf("无此编号, 含此关键字有:\n\n");
                        ob_search(input, warehouse_code);
                        printf("\n");
                        s_vision_input(input, sizeof(input), "请输入正确的出库订单编号:");
                        continue;
                    } else {
                        printf("\n以下为 %s 编号的出库记录\n", input);
                        ob_find(ob_search_code(input, warehouse_code), warehouse_code);
                        printf("\n");
                        str_copy(ob_note.code, input, 0, -1);
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入订单日期(YYYY-MM-DD):")
                while (1) {
                    if (date_parse(input, &ob_note.date) != ERR_OK) {
                        s_vision_input(input, sizeof(input), "日期格式错误, 请重新输入订单日期(YYYY-MM-DD):");
                        continue;
                    } else {
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入客户用户名:")
                str_copy(ob_note.customer, input, 0, -1);
                VISION_INPUT(input, WMS_BACK, "请输入货物名称:")
                str_copy(ob_note.goods.name, input, 0, -1);
                VISION_INPUT(input, WMS_BACK, "请输入货物规格:")
                str_copy(ob_note.goods.specification, input, 0, -1);
                VISION_INPUT(input, WMS_BACK, "请输入货物数量:")
                while (1) {
                    if (!num_is_int(input)) {
                        s_vision_input(input, sizeof(input), "数量应该输入整数, 请重新输入货物数量:");
                        continue;
                    } else {
                        num_parse_int(input, &ob_note.goods.quantity);
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入货物价格:")
                while (1) {
                    if (!num_is_int(input)) {
                        s_vision_input(input, sizeof(input), "价格应该输入整数, 请重新输入货物价格:");
                        continue;
                    } else {
                        num_parse_int(input, &ob_note.goods.price);
                        break;
                    }
                }
                VISION_INPUT(input, WMS_BACK, "请输入出库审查员:")
                str_copy(ob_note.manager, input, 0, -1);
                VISION_INPUT(input, WMS_BACK, "请输入收货地址:")
                str_copy(ob_note.destination, input, 0, -1);
                if (warehouse_code == NULL) {
                    VISION_INPUT(input, WMS_BACK, "请输入出库仓库编号:")
                    while (1) {
                        if (wh_search_code(input) < 0) {
                            printf("无此编号, 含此关键字有:\n\n");
                            wh_search(input);
                            printf("\n");
                            s_vision_input(input, sizeof(input), "仓库不存在, 请重新输入出库仓库编号:");
                            continue;
                        } else {
                            str_copy(ob_note.warehouse_code, input, 0, -1);
                            break;
                        }
                    }
                } else {
                    str_copy(ob_note.warehouse_code, warehouse_code, 0, -1);
                }
                ob_note.is_checked = 0; // 审批状态由 ob_update 保留原值
                ob_update(ob_search_code(ob_note.code, warehouse_code), &ob_note, warehouse_code);
                printf("更改完毕!\n");
                printf("\n更改后信息为如下:\n");
                ob_find(ob_search_code(ob_note.code, warehouse_code), warehouse_code);
                printf("\n");
                system("pause");
                break;
            case 5:
                system("cls");
                s_vision_input(input, sizeof(input), "请输入要删除的出库订单编号:");
                while (1) {
                    if (ob_search_code(input, warehouse_code) < 0) {
                        printf("无此编号, 含此关键字有:\n\n");
                        ob_search(input, warehouse_code);
                        printf("\n");
                        s_vision_input(input, sizeof(input), "请输入正确的出库订单编号:");
                        continue;
                    } else {
                        printf("\n");
                        int remove_row = ob_search_code(input, warehouse_code);
                        ob_find(remove_row, warehouse_code);
                        s_vision_input(input, sizeof(input), "请确认删除信息(y / n):");
                        if (str_cmp(input, "y") == 0) {
                            ob_remove(remove_row, warehouse_code);
                            printf("\n删除完毕!\n");
                            break;
                        } else {
                            printf("\n删除取消!\n");
                            break;
                        }
                    }
                }
                system("pause");
                break;
            case 6:
                system("cls");
                if (ob_list_unchecked(warehouse_code) == -1) {
                    system("pause");
                    break;
                }
                printf("\n输入 <- 返回\n\n");
                VISION_INPUT(input, WMS_BACK, "请输入要审核的出库订单编号:")
                {
                    int row = ob_search_code(input, warehouse_code);
                    if (row < 0) {
                        printf("无此编号\n");
                    } else {
                        int rc = ob_check(row, warehouse_code);
                        if (rc == ERR_OK) {
                            printf("\n审核通过!\n");
                            ob_find(row, warehouse_code);
                        } else if (rc == ERR_BAD_STATE) {
                            printf("\n审核失败: 该订单已审核\n");
                        } else if (rc == ERR_NOT_FOUND) {
                            printf("\n审核失败: 库存中无对应商品\n");
                        } else if (rc == ERR_STOCK_SHORT) {
                            printf("\n审核失败: 库存不足\n");
                        } else {
                            printf("\n审核失败\n");
                        }
                    }
                }
                system("pause");
                break;
            default:
                break;
            }
        } else if (current_page == REPORTPAGE) {
            if(menu_print_report(warehouse_code) == ERR_BAD_STATE) {
                err_print_action(ERR_BAD_STATE, "请先前往仓库信息设置中设置当前仓库");
                system("pause");
                current_page = MAINPAGE;
                continue;
            }
            char input[WMS_NAME_LEN];
            s_vision_input(input, sizeof(input), "\n请输入功能对应的序号:");
            int code;
            while (1) {
                int rc = num_parse_int(input, &code);
                if (rc == ERR_OK && code >= 0 && code <= 3) {
                    break;
                } else {
                    s_vision_input(input, sizeof(input), "\n输入非法, 请重新输入功能对应的序号:");
                    continue;
                }
            }
            switch (code) {
            case 0:
                current_page = MAINPAGE;
                break;
            case 1:
                system("cls");
                if (rp_print_stock(warehouse_code) != ERR_OK) {
                    printf("报表生成失败\n");
                }
                system("pause");
                break;
            case 2:
                {    
                    system("cls");
                    Date date_left;
                    Date date_right;
                    VISION_INPUT(input, WMS_BACK, "请输入开始日期(YYYY-MM-DD):")
                    while (1) {
                        if (date_parse(input, &date_left) != ERR_OK) {
                            s_vision_input(input, sizeof(input), "日期格式错误, 请重新输入订单日期(YYYY-MM-DD):");
                            continue;
                        } else {
                            break;
                        }
                    }
                    VISION_INPUT(input, WMS_BACK, "请输入结束日期(YYYY-MM-DD):")
                    while (1) {
                        if (date_parse(input, &date_right) != ERR_OK) {
                            s_vision_input(input, sizeof(input), "日期格式错误, 请重新输入订单日期(YYYY-MM-DD):");
                            continue;
                        } else {
                            break;
                        }
                    }
                    if (date_left.year * 10000 + date_left.month * 100 + date_left.day >
                        date_right.year * 10000 + date_right.month * 100 + date_right.day) {
                        printf("参数错误: 开始日期晚于结束日期\n");
                    } else if (rp_print_order(warehouse_code, date_left, date_right) != ERR_OK) {
                        printf("报表生成失败\n");
                    }
                    system("pause");
                    break;
                }
            case 3:
                {
                    system("cls");
                    Date date_left;
                    Date date_right;
                    VISION_INPUT(input, WMS_BACK, "请输入开始日期(YYYY-MM-DD):")
                    while (1) {
                        if (date_parse(input, &date_left) != ERR_OK) {
                            s_vision_input(input, sizeof(input), "日期格式错误, 请重新输入订单日期(YYYY-MM-DD):");
                            continue;
                        } else {
                            break;
                        }
                    }
                    VISION_INPUT(input, WMS_BACK, "请输入结束日期(YYYY-MM-DD):")
                    while (1) {
                        if (date_parse(input, &date_right) != ERR_OK) {
                            s_vision_input(input, sizeof(input), "日期格式错误, 请重新输入订单日期(YYYY-MM-DD):");
                            continue;
                        } else {
                            break;
                        }
                    }
                    if (date_left.year * 10000 + date_left.month * 100 + date_left.day >
                        date_right.year * 10000 + date_right.month * 100 + date_right.day) {
                        printf("参数错误: 开始日期晚于结束日期\n");
                    } else if (rp_print_goods(warehouse_code, date_left, date_right) != ERR_OK) {
                        printf("报表生成失败\n");
                    }
                    system("pause");
                    break;
                }
            default:
                break;
            }
        } else if (current_page == USERPAGE) {
            menu_print_user(warehouse_code);
            char input[WMS_INPUT_CAP];
            s_vision_input(input, sizeof(input), "\n请输入功能对应的序号:");
            int code;
            while (1) {
                int rc = num_parse_int(input, &code);
                if (rc == ERR_OK && code >= 0 && code <= 6) {
                    break;
                } else {
                    s_vision_input(input, sizeof(input), "\n输入非法, 请重新输入功能对应的序号:");
                    continue;
                }
            }
            if ((code == 5 || code == 6) && user != USR_ADMIN) {
                printf("权限不足\n");
                system("pause");
                continue;
            }
            switch (code) {
            case 0:
                current_page = MAINPAGE;
                break;
            case 1:
                system("cls");
                if (user == USR_GUEST) {
                    printf("已经是访客\n\n");
                } else {
                    user = USR_GUEST;
                    user_login(NULL);
                    printf("设定为访客成功\n\n");
                }
                system("pause");
                break;
            case 2:
                system("cls");
                if (user == USR_ADMIN) {
                    printf("已经是管理员\n\n");
                } else {
                    system("cls");
                    printf("输入 <- 返回\n\n");
                    VISION_INPUT(input, WMS_BACK, "\n输入管理员密码:")
                    char password[WMS_PASSWORD_LEN];
                    user_encipher(password, "我要申请管理员进行登入,请给我adminkey");
                    // e_aia=MVnHud#Ef!^^ab:`eY+hn#gTRpjirt;
                    if (str_cmp(input, password) == 0) {
                        user = USR_ADMIN;
                        user_login(warehouse_code);
                        printf("设定为管理员成功\n\n");
                    } else {
                        printf("密码错误\n\n");
                    }
                }
                system("pause");
                break;
            case 3:
                system("cls");
                if (user == USR_KEEPER) {
                    printf("已经是仓库管理员\n\n");
                } else {
                    system("cls");
                    printf("输入 <- 返回\n\n");
                    char name[WMS_NAME_LEN];
                    char warehouse_code_input[WMS_CODE_LEN];
                    char password[WMS_PASSWORD_LEN];
                    VISION_INPUT(name, WMS_BACK, "\n输入仓库管理员姓名:")
                    VISION_INPUT(warehouse_code_input, WMS_BACK, "\n输入仓库编号:")
                    VISION_INPUT(password, WMS_BACK, "\n输入仓库管理员密码:")
                    str_format(input, WMS_INPUT_CAP, "申请仓库管理员进行登入,%s,%s", name, warehouse_code_input);
                    char real_password[WMS_INPUT_CAP];
                    user_encipher(real_password, input);
                    if (str_cmp(password, real_password) == 0) {
                        enum USER user_temp = user;
                        user = USR_KEEPER;
                        if (user_login(warehouse_code_input) == ERR_INVALID_ARG) {
                            user = user_temp;
                            printf("仓库不存在!\n");
                        } else {
                            s_set_warehouse_code(warehouse_code_input);
                            printf("设定为仓库管理员成功!\n");
                        }
                    } else {
                        printf("密码错误\n\n");
                    }
                }
                system("pause");
                break;
            case 4:
                system("cls");
                if (user == USR_AUDITOR) {
                    printf("已经是仓库审核员\n\n");
                } else {
                    system("cls");
                    printf("输入 <- 返回\n\n");
                    char name[WMS_NAME_LEN];
                    char warehouse_code_input[WMS_CODE_LEN];
                    char password[WMS_PASSWORD_LEN];
                    VISION_INPUT(name, WMS_BACK, "\n输入仓库审核员姓名:")
                    VISION_INPUT(warehouse_code_input, WMS_BACK, "\n输入仓库编号:")
                    VISION_INPUT(password, WMS_BACK, "\n输入仓库审核员密码:")
                    str_format(input, WMS_INPUT_CAP, "申请仓库审核员进行登入,%s,%s", name, warehouse_code_input);
                    char real_password[WMS_INPUT_CAP];
                    user_encipher(real_password, input);
                    if (str_cmp(password, real_password) == 0) {
                        enum USER user_temp = user;
                        user = USR_AUDITOR;
                        if (user_login(warehouse_code_input) == ERR_INVALID_ARG) {
                            user = user_temp;
                            printf("仓库不存在!\n");
                        } else {
                            s_set_warehouse_code(warehouse_code_input);
                            printf("设定为仓库审核员成功!\n");
                        }
                    } else {
                        printf("密码错误\n\n");
                    }
                }
                system("pause");
                break;
            case 5:
                { // 用代码块避免重定义问题
                    system("cls");
                    printf("输入 <- 返回\n\n");
                    char name[WMS_NAME_LEN];
                    char warehouse_code_input[WMS_CODE_LEN];
                    VISION_INPUT(name, WMS_BACK, "\n输入仓库管理员姓名:")
                    VISION_INPUT(warehouse_code_input, WMS_BACK, "\n输入仓库编号:")
                    str_format(input, WMS_INPUT_CAP, "申请仓库管理员进行登入,%s,%s", name, warehouse_code_input);
                    char real_password[WMS_INPUT_CAP];
                    user_encipher(real_password, input);
                    printf("密码为:\n%s\n\n", real_password);
                    system("pause");
                    break;
                }
            case 6:
                {
                    system("cls");
                    printf("输入 <- 返回\n\n");
                    char name[WMS_NAME_LEN];
                    char warehouse_code_input[WMS_CODE_LEN];
                    VISION_INPUT(name, WMS_BACK, "\n输入仓库审核员姓名:")
                    VISION_INPUT(warehouse_code_input, WMS_BACK, "\n输入仓库编号:")
                    str_format(input, WMS_INPUT_CAP, "申请仓库审核员进行登入,%s,%s", name, warehouse_code_input);
                    char real_password[WMS_INPUT_CAP];
                    user_encipher(real_password, input);
                    printf("密码为:\n%s\n\n", real_password);
                    system("pause");
                    break;
                }
            default:
                break;
            }
        } else if (current_page == BACKUPPAGE) {
            menu_print_backup(warehouse_code);
            char input[WMS_NAME_LEN];
            s_vision_input(input, sizeof(input), "\n请输入功能对应的序号:");
            int code;
            while (1) {
                int rc = num_parse_int(input, &code);
                if (rc == ERR_OK && code >= 0 && code <= 4) {
                    break;
                } else {
                    s_vision_input(input, sizeof(input), "\n输入非法, 请重新输入功能对应的序号:");
                    continue;
                }
            }
            switch (code) {
            case 0:
                current_page = MAINPAGE;
                break;
            case 1:
                system("cls");
                bak_list();
                system("pause");
                break;
            case 2:
                system("cls");
                printf("输入 <- 返回\n\n");
                bak_list();
                VISION_INPUT(input, WMS_BACK, "\n请完整复制备份文件名:")
                if (bak_load(input) == ERR_OK) {
                    system("cls");
                    printf("恢复到时间%s成功\n", input);
                } else {
                    system("cls");
                    printf("恢复失败\n");
                }
                system("pause");
                break;
            case 3:
                system("cls");
                if (bak_create() == ERR_OK) {
                    printf("备份保存成功\n\n");
                } else {
                    printf("备份保存失败\n\n");
                }
                system("pause");
                break;
            case 4:
                system("cls");
                printf("输入 <- 返回\n\n");
                bak_list();
                VISION_INPUT(input, WMS_BACK, "\n请完整复制备份文件名:")
                if (bak_remove(input) == ERR_OK) {
                    system("cls");
                    printf("删除成功\n");
                } else {
                    system("cls");
                    printf("删除失败\n");
                }
                system("pause");
                break;
            default:
                break;
            }
        }
    }
}
