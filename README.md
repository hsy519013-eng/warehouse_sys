# 参考骨架：仓库管理信息系统（K&R 命名规范）

本目录只放**骨架**：文件头注释、该文件特有的命名约定与待登记标识清单、必要的 include、头文件卫哨。
**不含**任何函数实现、变量定义、结构体成员、枚举取值与业务流程。编码时按各 `.h` 顶部注释块列出的
「待登记清单」逐项实现，不要另起别名——清单就是名字的定案，改动要先进变更记录。

判据只有一份：`knr-style-guide.md`（表 10-3 命名规则为主，其余条款按需引用）。

---

## 一、目录结构

```
参考/
├── main.c                  程序入口（装配层，不属公共层也不属业务层）
├── README.md               本文件
├── common/                 公共层：不含任何业务概念
│   ├── types.h             跨层共享类型清单
│   ├── config.h            编译期常量 + 权限宏（WMS_ / PERM_）
│   ├── error_code.h        全局返回码（ERR_）
│   ├── error_msg.h/.c      错误码 → 面向用户的中文短句（err_）
│   ├── log.h/.c            面向排查的运行日志（log_）
│   ├── csv.h/.c            CSV 整表读写（csv_）
│   ├── table.h/.c          控制台表格输出（table_）
│   ├── pager.h/.c          列表分页（pager_）
│   ├── str.h/.c            字符串工具（str_）
│   └── num.h/.c            数值解析与格式化（num_）
└── biz/                    业务层：一个模块一套前缀
    ├── warehouse.h/.c      需求 A 仓库信息管理      wh_
    ├── stock.h/.c          需求 B 库存管理          st_
    ├── order.h/.c          需求 C 订单管理          od_
    ├── inbound.h/.c        需求 D 入库管理          ib_
    ├── outbound.h/.c       需求 E 出库管理          ob_
    ├── report.h/.c         需求 F 报表统计          rp_
    ├── cfg.h/.c            需求 G-2/G-3 参数与备份  cfg_
    ├── user.h/.c           需求 G-1 用户与角色权限  usr_
    └── notice.h/.c         需求 H 通知公告          notice_
```

---

## 二、模块前缀账本（定稿）

| 前缀 | 模块 | 文件 | 需求 | 备注 |
|---|---|---|---|---|
| `wh_` | 仓库信息 | `biz/warehouse.c` | A | 类型 `Warehouse` |
| `st_` | 库存 | `biz/stock.c` | B | 盘点用 `scan`，不用 `check` |
| `od_` | 订单 | `biz/order.c` | C | 审批归订单，见第四节第 1 条 |
| `ib_` | 入库 | `biz/inbound.c` | D | 枚举 `IB_*` |
| `ob_` | 出库 | `biz/outbound.c` | E | 原账本误记为 `od_`，已修正 |
| `rp_` | 报表 | `biz/report.c` | F | 四类报表，超 600 行按子功能拆 |
| `cfg_` | 系统参数/备份 | `biz/cfg.c` | G-2 G-3 | 原 `sysconf` 改名 |
| `usr_` | 用户与权限 | `biz/user.c` | G-1 | 从 `sysconf` 独立 |
| `notice_` | 通知公告 | `biz/notice.c` | H | 取全名不缩写 |
| `csv_` `table_` `pager_` `str_` `num_` `log_` `err_` | 公共层 | `common/*.c` | —— | 与业务层不得互相借前缀 |
| `ERR_` `WMS_` `PERM_` | 域前缀 | 头文件宏与枚举 | —— | **不是模块前缀**，不随模块增减而改 |

`ERR_` / `WMS_` / `PERM_` 是横跨全项目的域前缀。即使已有 `usr_` 模块，权限宏仍写
`PERM_OD_APPROVE`，不得改成 `USR_OD_APPROVE`。——这是最容易做错的一处。

---

## 三、与现有项目的改名对照

| 现有文件 | 参考骨架中的位置 | 原因（条款） |
|---|---|---|
| `biz/page_manage.c` | `common/pager.c` | `manage` 不在白名单（表 10-3 函数行）；需求 A–H 无对应功能，不成立为业务模块 |
| `biz/sysconf.c` | `biz/cfg.c` + 新建 `biz/user.c` | `sysconf` 与 POSIX `<unistd.h>` 标准函数同名；且一名盖住参数、备份、用户三职 |
| `public/error_handle.c` | `common/error_msg.c` + `common/log.c` | `handle` 不在白名单；表 10-6「文案分层」要求 msg 与 log 分开 |
| `public/utils.c` | `common/str.c` + `common/num.c` | （五）4 禁公共大杂烩；`util_` 前缀等于无前缀 |
| `public/config.h` | `common/config.h`（职责收窄为编译期宏） | 与 `sysconf` 一义多名，划清后运行期参数归 `cfg.h` |
| `public/` | `common/` | 规范正文一律称「公共层」（惯例建议，非硬规则） |
| `warehouseSYS.exe` | `warehouse_sys.exe` | 反面模式 #9 大小写漂移 |
| `main.c`（在 public 下） | 项目根 | 入口不属于公共层（分层问题，仅提示，不在命名职责内） |

---

## 四、规范内部不一致登记（编码前必须裁决）

以下五处是**规范自身**的矛盾或与常规命名空间的冲突，不是使用者的错。按下列处置执行，
并登记到 `00-文档/04-变更记录.md`（格式：日期 / 涉及文件 / 原设计 / 现做法 / 原因 / 影响范围）。

1. **`od_` 归属冲突。** `naming-rules.md` 的示例账本把 `od_` 记在 `biz_outbound.c`（出库）名下；
   但表 10-3 的宏正例 `PERM_OD_APPROVE` 是审批，出库单只有「审核」没有「审批」，该宏只可能属订单。
   **处置：`od_` = 订单，`ob_` = 出库。** 依据是语义证据强于示例账本。

2. **表 10-3 的函数正例 `ib_shelve` 中，`shelve` 不在同表白名单内**（白名单 22 个动词无此项）。
   **处置：上架含状态推进 + 写库存，统一用 `ib_commit`。** 确需与过账区分时，先把 `shelve`
   登记为白名单扩展并注明理由，不得直接取名 `ib_shelve` 了事。

3. **表 10-3 的函数正例 `st_warn_scan` 语序是「前缀\_名词\_动词」，与同表规则的「前缀\_动词\_名词」
   及 `wh_add` / `od_commit` 等实例不符。** **处置：按规则取 `st_scan_warn`。** 待规范修订后统一。

4. **规范正文已给定、但动词不在白名单的固定名**：`str_trim`（（七）正文「读一行用 `fgets` +
   `str_trim`」）、`num_parse_long`（（七）正文）、`csv_free`（（六）「`csv_load` 成功必须对应
   `csv_free`」）。这三个是规范**直接指定**的名字，照用，不视为违规；但**不得以它们为先例**
   再扩展新的白名单外动词。

5. **白名单缺口（生命周期类与具体业务动作）**：`close` / `free` 这类资源释放动词，以及
   `pick` / `ship` / `shelve` / `push` / `send` 这类具体业务动作，都不在表 10-3 的 22 个
   白名单动词内。处置顺序是固定的：
   a) **能改写成白名单动词的一律改写**：上架 → `ib_commit`，拣货 / 发货 → `ob_commit`，
      定向推送 → `notice_submit`，查询 → `find` / `list`。这一步不允许跳过。
   b) **改写后语义会撒谎的，才登记为白名单扩展**，并在变更记录写明「原名 / 拟用名 /
      为何无法改写 / 影响文件」。本骨架中只有 `log_close` 属此类——把「关闭句柄」说成
      `log_save` 会让读者以为在写盘，这比违规更坏。它与 `csv_free` 同性质。

6. **`sysconf` 撞 POSIX 标准函数名** `long sysconf(int name)`。任何文件一旦包含 `<unistd.h>`
   就有撞名风险，且报错信息极难定位。**处置：改 `cfg_`。**

---

## 五、本骨架不含的内容（刻意留空）

- 无函数实现、无函数原型（原型与实现随编码一并落地，避免 `.h` 与 `.c` 两处维护同一段话，见表 10-4）
- 无变量定义、无结构体成员、无枚举取值
- 无业务流程、无错误码具体数值（编号为建议值，编码时定稿）
- `.c` 里只有 `#include` 与 `TODO(姓名, 日期)` 占位，符合表 10-4「待办必须带责任人与日期」

每个 `.h` 顶部注释块的结构固定为：命名约定（前缀/类型/枚举/权限/取消项）+ 待登记函数清单 +
待登记枚举值。编码时把清单里的名字逐一变成原型，名字不允许另起。

---

## 六、落地时要同步的地方

- [ ] 头文件卫哨：本骨架用 `WMS_文件名大写_H`，迁移时逐个核对
- [ ] `#include` 路径：本骨架用 `../common/x.h` 相对路径；若 `tasks.json` 已加 `-I.`，可改平铺写法
- [ ] `.vscode/tasks.json` 的源文件列表与 `-o` 输出名
- [ ] `.vscode/launch.json` 的 `program`
- [ ] 全仓 `grep` 旧名：`page_manage`、`sysconf`、`error_handle`、`utils`、`warehouseSYS`
- [ ] README 与文档里的旧文件名
- [ ] 批量改名**不升** `@version`；只有接口签名变化才升主版本（规范第十节）
- [ ] 改完跑一次 `clang-format -i`（规范第九节配置）
