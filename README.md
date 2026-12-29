# 仓库管理信息系统（WMS）

用 C99 编写的控制台仓库管理程序。程序有两个入口：`--visionable` 进入的交互式可视化菜单，以及 `-wh / -ib / -ob / -s / -rp / -bk / -u` 命令行子命令。业务数据以 CSV 文件保存在 `csv/`，运行时状态与中间文件在 `temp/`，备份在 `backup/`。

> 仅支持 Windows：清屏用 `cls`、暂停用 `pause`，备份与备份列表用 `system()` 调 `mkdir / copy / dir / rmdir`，身份文件路径写作 `.\temp\user.bin`。
> 源码与数据文件均为 GBK 编码，请在简体中文代码页的控制台运行；用 VS Code 打开时需按 GBK 重新打开。

## 一、目录结构

```
warehouse_sys/
├── main.c                 入口：命令行解析（s_console_parse）+ 可视化界面（s_vision_system）
├── README.md
├── warehouseSYS.exe       编译产物（需自行编译生成）
├── warehouse_sys.log      运行日志（追加写入）
├── .vscode/               编译与调试配置（tasks.json / launch.json）
├── common/                公共层：不含业务概念
│   ├── types.h            跨层共享类型：Date、Warehouse、StockItem、Goods、InboundNote、OutboundNote、Table、enum Page
│   ├── config.h           编译期常量与文件路径宏（WMS_）
│   ├── error_code.h       全局返回码（ERR_）
│   ├── error_msg.h/.c     返回码 → 中文短句（err_）
│   ├── log.h/.c           运行日志（log_）
│   ├── csv.h/.c           整表 CSV 读写（csv_）
│   ├── table.h/.c         CSV 行解析与控制台表格打印（table_）
│   ├── str.h/.c           字符串工具（str_）
│   ├── num.h/.c           数值解析与比较（num_）
│   ├── date.h/.c          日期校验 / 解析 / 格式化（date_）
│   └── menu.h/.c          各页面菜单打印（menu_）
├── biz/                   业务层
│   ├── warehouse.h/.c     仓库信息管理           wh_
│   ├── stock.h/.c         库存管理               st_
│   ├── inbound.h/.c       入库单管理             ib_
│   ├── outbound.h/.c      出库单管理             ob_
│   ├── report.h/.c        库存 / 订单 / 商品报表 rp_
│   ├── backup.h/.c        数据备份、恢复与删除   bak_
│   └── user.h/.c          身份状态与访问密码     user_ / enum USER
├── csv/                   业务数据表
├── temp/                  运行时状态与中间文件
├── backup/                备份目录（每份备份一个 YYYY-MM-DD-HH-MM-SS 目录）
└── warehouse_sys.log
```

## 二、编译与运行

环境：Windows + MinGW gcc（C99）。

```bash
# 在项目根目录执行（或 VS Code 中 Ctrl+Shift+B，任务定义见 .vscode/tasks.json）
gcc -std=c99 -I. -Icommon -Ibiz common/*.c biz/*.c main.c -o warehouseSYS.exe
```

程序内部所有数据路径都是相对路径（`csv/...`、`temp/...`、`backup/...`），**必须在项目根目录下运行**。

```bash
warehouseSYS.exe --help                       # 总帮助
warehouseSYS.exe --version                    # 版本号
warehouseSYS.exe --visionable                 # 进入可视化界面
warehouseSYS.exe --test                       # 进入可视化界面，退出后暂停
warehouseSYS.exe -u --status                  # 查看当前身份
warehouseSYS.exe -s --list -a                 # 按当前仓库查看库存
warehouseSYS.exe -rp --order 2026-11-01 2026-11-30
```

`temp/user.bin` 记录上次设定的身份（角色密文 + 绑定仓库编号），每次启动 `user_check` 读回，所以设定一次身份后后续命令都以该身份执行。

## 三、数据文件

### csv/（列顺序即代码中枚举的下标）

| 文件 | 列 |
|---|---|
| `csv/warehouse.csv` | 仓库编码, 仓库名称, 仓库位置, 仓库面积, 仓库管理员 |
| `csv/stockitem.csv` | 商品编号, 商品名称, 商品规格, 商品数量, 预警下限, 预警上限, 商品成本, 商品单价, 商品所在仓库编号, 商品在仓库中位置, 是否已上架（1/0） |
| `csv/inbound.csv` | 订单编号, 订单日期（YYYY-MM-DD）, 供应商名称, 货物名称, 货物规格, 货物数量, 货物价格, 入库审查员, 入库仓库编号, 是否审批（是/否） |
| `csv/outbound.csv` | 订单编号, 订单日期（YYYY-MM-DD）, 客户用户名, 货物名称, 货物规格, 货物数量, 货物价格, 出库审查员, 收货地址, 出库仓库编号, 是否审批（是/否） |

CSV 无转义规则：字段内不得出现逗号与换行，单行长度不超过 511 字节；单表数据行上限为 `WMS_MAX_LINES`（512）。

### temp/ 与 backup/

| 路径 | 说明 |
|---|---|
| `temp/user.bin` | 身份状态：第一行为角色密文（`USR_ADMIN` / `USR_KEEPER` / `USR_AUDITOR` / `USR_GUEST` 经 `user_encipher` 变换）；第二行为绑定仓库编号（仓库管理员、仓库审核员必有；管理员设过当前仓库时才有） |
| `temp/differ.csv` | 核对结果（编号,系统数量,实际数量），`-s --check` 与可视化的核对 / 更新生成 |
| `temp/goods_report.csv` | 商品报表中间文件（每次执行商品报表覆盖） |
| `temp/dir_temp.csv` | 备份列表导出文件（由 `dir /b` 生成） |
| `temp/W010核对.csv` | 校验文件示例：首行表头，第一列商品编号、第二列实际数量 |
| `backup/<YYYY-MM-DD-HH-MM-SS>/` | 一份备份，内容是备份时刻的全部 `csv/*.csv` |
| `warehouse_sys.log` | 启动、备份等事件的日志，每次运行追加 |

## 四、身份与权限

四种身份（`enum USER`）：访客 `USR_GUEST`、管理员 `USR_ADMIN`、仓库管理员 `USR_KEEPER`、仓库审核员 `USR_AUDITOR`。

**当前仓库**：仓库管理员、仓库审核员在设定身份时绑定仓库；管理员可用 `-wh --nowcode [仓库编码]` 或可视化"设定当前仓库"设置（也可以不设）；访客没有当前仓库。当前仓库为空的员工身份，在 `-ib / -ob` 下查看的是全部仓库的记录（录入、修改时需显式给出仓库编号），在 `-s / -rp` 下会被提示"请先设置当前仓库"。

### 可视化界面

| 页面 | 允许进入的身份 | 页面内再限制 |
|---|---|---|
| 1 仓库信息管理 | 管理员 | — |
| 2 库存管理 | 管理员、仓库管理员、仓库审核员 | 录入/修改/删除/更新数量/上架/下架（4~6、8~10）仅管理员、仓库管理员 |
| 3 入库订单管理 | 管理员、仓库管理员、仓库审核员 | — |
| 4 出库订单管理 | 管理员、仓库管理员、仓库审核员 | — |
| 5 报表统计 | 管理员、仓库管理员、仓库审核员 | — |
| 6 用户与权限 | 全部身份 | 查看仓库管理员 / 仓库审核员密码（5、6）仅管理员 |
| 7 数据与备份 | 管理员 | — |

### 命令行

| 命令 | 允许的身份 |
|---|---|
| `--version` `--help` `--visionable` `--test` | 全部身份 |
| `-wh --warehouse` / `-w` | 管理员、仓库管理员、仓库审核员 |
| `-wh` 其余子命令（含 `--nowcode`） | 仅管理员 |
| `-bk`（全部子命令） | 仅管理员 |
| `-u --help` `--status` `--setadmin` `--setkeeper` `--setauditor` `--setguest` | 全部身份 |
| `-u --getkeeper` `--getauditor` | 仅管理员 |
| `-ib` / `-ob` 的 `--help` `--add` | 全部身份 |
| `-ib` / `-ob` 的 `--list` `--remove` `--change` `--check` | 管理员、仓库管理员、仓库审核员 |
| `-s` 的 `--help` `--list` `--check [文件]` | 管理员、仓库管理员、仓库审核员 |
| `-s` 的 `--add` `--remove` `--change` `--check -c` `--shelf` | 管理员、仓库管理员 |
| `-rp`（整组） | 管理员、仓库管理员、仓库审核员 |

无权时打印"权限不足"。缺少参数打印"缺少参数"并附用法，参数格式或取值非法打印"参数错误"。

### 访问密码

- 管理员密码由内置口令 `我要申请管理员进行登入,请给我adminkey` 经 `user_encipher` 得到。
- 仓库管理员 / 仓库审核员密码由 `申请仓库管理员进行登入,<姓名>,<仓库编号>` / `申请仓库审核员进行登入,<姓名>,<仓库编号>` 经 `user_encipher` 得到；管理员可用 `-u --getkeeper [姓名] [仓库编号]`、`-u --getauditor [姓名] [仓库编号]` 取得该密码再交给本人。
- 身份设定成功后写回 `temp/user.bin`，同时更新进程内 `warehouse_code`。

## 五、命令行参考

### -wh 仓库信息

```
-wh --list   -l  -a                 列出全部仓库
-wh --list   -l  -s [关键字]        按关键字筛选仓库
-wh --add    -a  [仓库编码] [仓库名称] [仓库位置] [仓库面积] [仓库管理员]
-wh --remove -r  [仓库编码]
-wh --change -c  [仓库编码] [-name|-location|-area|-manager 新值] ...
-wh --warehouse -w                  查看当前仓库
-wh --nowcode [仓库编码]            设置当前仓库（管理员）
```

`--change` 的字段名必须带 `-`，可一次给多组；`-wh --add` 后会用 `wh_find` 打印录入结果。

### -u 身份

```
-u --status
-u --setadmin   [密码]
-u --setkeeper  [姓名] [仓库编号] [密码]
-u --setauditor [姓名] [仓库编号] [密码]
-u --setguest
-u --getkeeper  [姓名] [仓库编号]        （管理员）
-u --getauditor [姓名] [仓库编号]        （管理员）
```

### -ib 入库 / -ob 出库

```
-ib --list   -l -a                  当前仓库（或全部）入库记录
-ib --list   -l -s [关键字]         按关键字筛选
-ib --add    -a [订单编号] [订单日期] [供应商名称] [货物名称] [货物规格] [货物数量] [货物价格] [入库审查员] [仓库编号?]
-ib --remove -r [订单编号]
-ib --change -c [订单编号] [-date|-supplier|-name|-specification|-quantity|-price|-manager|-warehouse 新值] ...
-ib --check  -C [订单编号1] [订单编号2] ...
```

`-ob` 参数位置相同，只是第 3 个字段为 `[客户用户名]`、第 8 个为 `[出库审查员]`，并多一个 `[收货地址]`（在审查员之后）：

```
-ob --add    -a [订单编号] [订单日期] [客户用户名] [货物名称] [货物规格] [货物数量] [货物价格] [出库审查员] [收货地址] [仓库编号?]
-ob --change -c [订单编号] [-date|-customer|-name|-specification|-quantity|-price|-manager|-destination|-warehouse 新值] ...
```

末尾的 `[仓库编号]` 只在当前仓库为空（如访客、未设仓库的管理员）时需要，绑定了当前仓库的身份由系统自动填入。`--check` 一次可给多个订单编号，逐个输出成功 / 失败；订单不存在或不属于当前仓库时提示失败。审核通过时按"货物名称 + 规格"在订单所属仓库匹配商品并增加（入库）或扣减（出库）库存数量；已审核的订单不能重复审核，出库库存不足时审核失败且不改审批状态，库存中无对应商品时审核失败。可视化"修改"订单页与命令行 `--change` 不改变是否审批。

### -s 库存

```
-s --list   -l -a                  全部商品
-s --list   -l -s [关键字]         按关键字筛选
-s --list   -l -e                  超上下限（预警）商品
-s --add    -a [商品编号] [商品名称] [商品规格] [商品数量] [预警下限] [预警上限] [商品成本] [商品单价] [商品位置]
-s --remove -r [商品编号]
-s --change -c [商品编号] [-name|-specification|-quantity|-low_limit|-high_limit|-purchase_price|-selling_price|-location 新值] ...
-s --check  -C [文件路径]          核对，结果写入 temp/differ.csv
-s --check  -C -c [文件路径]       核对并按实际数量更新库存
-s --shelf  -s --on  [商品编号...]  上架
-s --shelf  -s --off [商品编号...]  下架
```

校验文件格式：首行为表头，第一列商品编号、第二列实际数量；只核对属于当前仓库的商品，编码不存在的行跳过。

### -rp 报表（统计范围均为当前仓库）

```
-rp --stock                          库存报表
-rp --order [开始日期] [结束日期]    订单报表
-rp --goods [开始日期] [结束日期]    商品报表
```

日期格式 `YYYY-MM-DD`，区间为闭区间。字段口径：库存成本、库存市值、潜在毛利按 `stockitem.csv` 数量 × 进价 / 售价得出；周转率 = 出库量 ÷ 当前库存（保留两位小数，库存为 0 记 0.00）；利润 = 出库量 ×（售价 - 成本）。商品报表按"货物名称 + 规格"匹配订单行，并把结果写入 `temp/goods_report.csv`。

### -bk 备份（仅管理员）

```
-bk --list   -l               列出 backup/ 下全部备份目录
-bk --save   -s               生成一份新备份
-bk --remove -r [备份目录名]   删除指定备份
-bk --load   -L [备份目录名]   用指定备份覆盖 csv/ 下的全部表
```

## 六、可视化菜单

`--visionable` / `--test` 进入后，主菜单提供 7 个页面：仓库信息管理、库存管理、入库订单管理、出库订单管理、报表统计、用户与权限、数据与备份；`0` 退出进程。

| 页面 | 菜单项 |
|---|---|
| 仓库信息管理 | 1 查看全部仓库 / 2 查看含关键字的仓库 / 3 录入新仓库 / 4 修改仓库信息 / 5 删除仓库 / 6 设定当前仓库 / 0 返回 |
| 库存管理 | 1 查询全部商品 / 2 关键字查找商品 / 3 查询超上下限的商品 / 4 录入新商品 / 5 修改商品信息 / 6 删除商品 / 7 核对库存信息 / 8 从其他文件更新商品库存数量 / 9 上架商品 / 10 下架商品 / 0 返回 |
| 入库订单管理 | 1 查询全部 / 2 关键字查询 / 3 录入 / 4 修改 / 5 删除 / 6 确认未验收的入库记录 / 0 返回 |
| 出库订单管理 | 1 查询全部 / 2 关键字查询 / 3 录入 / 4 修改 / 5 删除 / 6 审核出库申请 / 0 返回 |
| 报表统计 | 1 库存报表 / 2 订单报表 / 3 商品报表 / 0 返回 |
| 用户与权限 | 1 设置为访客 / 2 设置为管理员 / 3 设置为仓库管理员 / 4 设置为仓库审核员 / 5 查看仓库管理员密码 / 6 查看仓库审核员密码 / 0 返回 |
| 数据与备份 | 1 查看所有备份 / 2 恢复到备份 / 3 保存当前为备份 / 4 删除指定备份 / 0 返回 |

录入类流程中随时输入 `<-`（`WMS_BACK`）可放弃当前操作并返回菜单（由 `VISION_INPUT` 宏判断后 `break`）。删除、上下架、更新数量、覆盖恢复等操作会先显示目标信息并要求输入 `y` 确认。

## 七、分层与命名约定

- **装配层** `main.c`：只做命令行解析、页面切换与调用编排；不直接读写 CSV。
- **业务层** `biz/`：每个模块一个 `.h/.c`，统一以"整表 `csv_load` → 内存 `Table` 修改 → `csv_save`"的方式落盘；对外函数返回 `ERR_*`（0 成功、负值失败），用行下标的查询函数以负数表示失败（`-1` 未找到，其余为返回码）。
- **公共层** `common/`：不含业务概念；`types.h` 收纳跨模块共享类型，`config.h` 只放编译期常量，文件路径宏统一在 `config.h`。

前缀账本：

| 前缀 | 模块 / 含义 | 代表符号 |
|---|---|---|
| `wh_` | 仓库 | `wh_add`、`wh_search_code`、`enum WarehouseCol` |
| `st_` | 库存 | `st_scan`、`st_adjust`、`st_adjust_quantity`、`enum StockItemCol` |
| `ib_` | 入库 | `ib_create`、`ib_list_unchecked`、`enum InboundCol` |
| `ob_` | 出库 | `ob_create`、`ob_check`、`enum OntboundCol` |
| `rp_` | 报表 | `rp_print_stock` |
| `bak_` | 备份 | `bak_create`、`bak_load` |
| `user_` | 身份 | `user_encipher`、`user_login`、`user_check`、`enum USER` |
| `csv_` `table_` `str_` `num_` `date_` `log_` `err_` `menu_` | 公共层 | `csv_load`、`table_print_all`、`str_copy`、`num_parse_int`、`date_parse`、`log_save`、`err_print`、`menu_print_main` |
| `ERR_` `WMS_` `USR_` | 域前缀，不归模块 | `ERR_OK`、`WMS_MAX_LINES`、`USR_KEEPER` |

其它约定：类型用 PascalCase（`Warehouse`、`InboundNote`、`Table`），枚举值用模块前缀大写（`IB_CODE`、`ST_QUANTITY`、`USR_ADMIN`），宏全大写（`WMS_CODE_LEN`、`WMS_BACK`）；文件内静态函数用 `s_` 前缀（`s_is_in_warehouse`、`s_set_warehouse_code`），文件内静态数据用 `g_` 前缀（`log.c` 的 `g_log_fp`）；每个函数上方用 `@brief` / `@param` / `@return` / `@note` 注释块说明行为与返回码。

## 八、已知限制与待完成

- 入库、出库审核（`ib_check` / `ob_check`）通过时按"货物名称 + 规格 + 仓库编号"匹配 `stockitem.csv` 中的商品并增减数量（`st_adjust_quantity`）；匹配不到商品时审核失败，出库库存不足时审核失败。此前已在旧版本中标为"是"的订单未补记库存；审核未联动库存前的历史数据需自行核对。订单录入时没有商品编号列，因此同一仓库内若存在同名同规格的多条商品，只会调整第一条。
- 删除仓库、删除商品、删除订单不做级联或引用检查（例如删除仓库后其库存与订单仍在表中）。
- 字符串复制 `str_copy` 本身没有容量参数；当前通过可视化输入缓冲上限 63 字节、命令行参数长度校验（不超过 63 字节）以及表格单元格按 `WMS_TABLE_LEN - 1` 截断来避免越界。
- 备份、备份列表与恢复依赖 Windows 的 `mkdir / copy / dir / rmdir`；备份目录名由秒级时间戳生成，备份名未做格式校验就拼进 shell 命令；恢复会直接覆盖当前 `csv/`，不预先备份。
- 报表只实现了库存、订单、商品三种，需求 F 中的盘点报表、绩效报表没有实现。
- 命令行 `-ib / -ob --change -warehouse` 对绑定了当前仓库的身份不生效（`ib_update` / `ob_update` 会用当前仓库覆盖）。
- 程序没有调用控制台代码页设置函数，中文输出依赖运行环境默认的 936 代码页。
