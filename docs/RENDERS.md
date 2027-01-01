# 余白历史界面 · 渲染/示意，非实机截图

仅展示 Mac 原型的设计演变。没有可核实的 RC4 页面图。图片均为既有 PNG 原件，未重绘。两版都由 AppKit 在 --render-test 模式使用内存数据库输出，图中数值为测试状态。

## Mac 0.1 · 渲染/示意，非实机截图

来源为 KotobaPaper-1798700414664/evidence。项目 build.sh、src/mac.mm 和下列 11 张图均与原 SHA256.txt 相符。

| 首页 | 正面 | 答案 |
| --- | --- | --- |
| ![0.1 首页渲染](mac-0.1-render/home.png) | ![0.1 正面渲染](mac-0.1-render/front.png) | ![0.1 答案渲染](mac-0.1-render/back.png) |

[词库](mac-0.1-render/decks.png) · [设置](mac-0.1-render/settings.png) · [数量](mac-0.1-render/counts.png) · [输入报错](mac-0.1-render/counts-error.png) · [统计](mac-0.1-render/stats.png) · [已掌握](mac-0.1-render/known.png) · [时钟](mac-0.1-render/clock.png) · [待机](mac-0.1-render/sleep.png)

## Mac 0.3 隔离演示 · 合成样本 · 渲染/示意，非实机截图

来源为 YohakuDemo.P3nt5k36/work/render.3QeNx0fZ。版本来自 build.sh 与 src/mac.mm，输出流程见 verify-render.sh。三组 render 输出的 13 张图逐文件一致。首页、数量、输入报错、时钟、已掌握、设置、统计与 0.1 同名图 SHA-256 相同，复用上方文件。其余六张如下。

| 正面 | 答案 | 详情 |
| --- | --- | --- |
| ![0.3 正面渲染](mac-0.3-render/front.png) | ![0.3 答案渲染](mac-0.3-render/back.png) | ![0.3 详情渲染](mac-0.3-render/details.png) |

[词库](mac-0.3-render/decks.png) · [主题](mac-0.3-render/topics.png) · [待机](mac-0.3-render/sleep.png)

每张图的摘要见[文件清单](../MANIFEST.sha256)。
