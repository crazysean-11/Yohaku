# 余白 · Yohaku RC4

面向 Kindle 8 和 KOReader PW2 的离线日语词卡插件。**仅供已有 RC3 和指定 RC2 后端的用户原位升级。Kindle 实机尚未验证。** 本目录保留可重建升级包的源码、后端源码和原交付件。无法从空白设备开始安装。

[升级与回退原文](delivery/升级与回退.md) · [历史界面图集](docs/RENDERS.md) · [文件与 SHA-256](MANIFEST.sha256)

## 学习流程

首页将到期复习与新词分开，可任选一项开始。点卡面看答案，再选忘记、记得、模糊或掌握。可切换词库、设置每日新词数（0–999）和每组词数（1–100）。复习与新词分别分组，尾组可以不足一组。

- 日本时间凌晨 4 点切日。每日新词设为 0 时只复习。主动追加的新词单独计数。
- 新词直接掌握也占一个名额，忘记或模糊后的重现不重复计数。同日跨库共用额度，调整设置、词库或跨日会重算计划。
- 升级后旧混合队列可能重排。评分和保存沿用 RC2 后端。队列不符时，Lua 会检查锁、版本和日期，再以事务更新原库 k 表的 queue、mode、u、rev。没有变更表结构，仍会写入学习数据。

## 安装与回退

1. 完成评分，完全退出 KOReader 后连接 USB。在电脑上另建私有备份，完整复制用户盘的 `koreader/plugins/yohaku_rc1.koplugin/` 与 `yohaku-study-01/`，包含标记文件、数据库和旁文件。核对文件数、大小及摘要。勿将备份放进源码目录。
2. 在本目录运行 `shasum -a 256 -c MANIFEST.sha256`。另用 `shasum -a 256 文件路径` 核对设备插件下的两个文件。任一缺失或不符就停止。
   - RC3 `main.lua` 为 `aa04a37f9253636a0bdf605e813f965f2dc743e02f3436d001f2fff39d386909`
   - RC2 `bin/yohaku` 为 `5940329d2f81de276ef41db8e2c33606a5bed25b225679eff8cc0bd51240a667`
3. 从 [原升级包](delivery/Yohaku-RC4-Upgrade.zip) 解压或直接取 [RC4 main.lua](delivery/koreader/plugins/yohaku_rc1.koplugin/main.lua)。将它以未占用的 `main.rc4.new` 名称复制到原插件目录，核对 SHA-256 为 `fee950283487a341c005a76663b2beb19d29659d58a0fa2a162feb9afa433dd8`。将旧文件改为未占用的 `main.rc3.bak`，再把新文件改为 `main.lua`。保留原目录名、后端、`_meta.lua` 和数据。如中断，先恢复旧文件名。
4. 安全弹出并打开余白，核对词库、数量、进度及分组。评分未确认时先退出重查，避免重复评分。
5. **回退**时完全退出，另存最新插件和完整数据。将新文件改为未占用的 `main.rc4.bak`，把 `main.rc3.bak` 改回 `main.lua` 并核对 RC3 摘要。保留当前库，RC3 会按旧规则计数。仅在确需恢复数据时才恢复同一时点的整个备份，后续记录不会自动合并。

## 源码与验证范围

- `source/` 保留 RC4 原目录的全部 Lua、Python 和 `project/` 源码。以 RC3 的 `rc3.lua` 为基线，`build.py` 合并 plan、queue 和 home，得到 `main.lua`。后端目录与 RC2 原构建输入逐文件相同。设备还依赖 KOReader 的 UI、字体、LuaJIT FFI、LuaFileSystem 和 lua-ljsqlite3。升级包只含一份 Lua，不提供初始库、设备后端二进制或 KOReader。
- 在空白工作副本中复现打包时，以 `source/` 为工作目录，先创建其下的 `delivery/` 并放入原版《升级与回退.md》，再依次使用 Python 3 运行 build.py 和 pack.py。打包脚本要求目标 ZIP 尚不存在。根目录的 delivery 是原交付件。compile.py 和 check.py 引用了特定 Mac 上的 Parallels Lua 动态库，未附带该库。check.py 依赖以 YB_TRIAL 和 YB_MAC_SANDBOX 指向 ./lab 的本地 rc2mac，仅可在空白隔离副本中使用。
- 本机核对过 RC2 至 RC4 的交付摘要、RC3 基线、RC4 源码及 ZIP 唯一成员。在临时副本重建的 Lua 和 ZIP 与原件逐字节一致。Lua 加载编译通过。Mac 编译的后端与合成 SQLite 测试通过，覆盖 20 新词、35 复习、13 词尾组、直接掌握、重现、重开、额外学习、零额度及队列 SQL 提交与回滚。
- **未在 Kindle 或设备版 KOReader 运行。** 实机 LuaJIT 绑定和锁、字体排版、触控、墨屏刷新、休眠、断电、升级和回退均待验证。未复编 ARM 二进制。测试通过不代表设备数据安全已有保证。

## 界面图与来源

**Mac 原型 0.1 与隔离演示 0.3 · 渲染/示意，非实机截图。** [17 张历史图及逐图版本](docs/RENDERS.md)来自项目已有 AppKit 测试输出。旧版功能和计数可能与 RC4 不同。未找到可核实的 RC4 渲染图或 Kindle 运行截图。

## 数据与第三方许可

以下依据随项目保存的来源记录，尚未完成公开再分发审查。未给项目代码擅自指定许可证。公开前需确认代码权属、许可选择、KOReader 插件兼容要求及图片内容授权。

- 学习记录保存在设备的 yohaku-study-01 下。未收录学习库、个人进度、日志、备份、凭证、完整词库或演示数据库。测试脚本构造虚拟条目。原词库有 6,832 条参考记录，词义、音调与分级未逐条人工核准。
- **源码中仍有词典衍生数据。** RC3 基线和 RC4 的 Lua 及 ZIP 中含 1,473 项词形、读音和词类映射。根据 RC3 构建记录，使用 [EDRDG JMdict](https://www.edrdg.org/jmdict/j_jmdict.html)（经 scriptin/jmdict-simplified，2026-12-28）及 UniDic 记录筛选、匹配并转成中文活用和自他标签。JMdict 衍生部分按来源标明 [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)，公开前核实署名、修改说明、相同方式共享范围和单独 ZIP 的随附声明。该条款不能直接代替项目代码许可证。
- UniDic 现代书面语 3.1.1 采用 [BSD 声明](notices/UniDic-BSD.txt)，署名 The UniDic Consortium、Teruaki Oka。原型词库的 JLPT 标签来源为 Jonathan Waller 的 [Tanos](https://www.tanos.co.uk/jlpt/sharing/) 和 Bluskyo 整理版（[MIT 声明](notices/Bluskyo-MIT.txt)）。原始 CC BY 版本及范围待核，整理许可不能覆盖全部上游内容。历史渲染图可能显示词条、例句、译文，需单独核实。
- `source/project/sqlite3.c` 和 `sqlite3.h` 为 SQLite 3.55.0，保留上游公有领域声明。未打包 KOReader、Parallels 或其运行库。
