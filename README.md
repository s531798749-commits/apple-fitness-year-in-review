# Apple 健身年度报告 · Apple Fitness Year in Review

**中文教程** · [English guide](README.en.md) · [下载项目 ZIP](https://github.com/s531798749-commits/apple-fitness-year-in-review/archive/refs/heads/main.zip) · [查看视频分镜](docs/storyboard.jpg)

把 iPhone「健康」导出的 ZIP 变成一支 **39.2 秒**的健身年报。选中文或 English，可加自己的音乐，一次生成 1080p 和 4K 两个竖屏 MP4，另附一份数据核对表。视频为 60 帧/秒，全程在 Mac 本地制作。

![模拟数据生成的中文视频预览，含身体变化、活动、锻炼和站立四个章节](docs/preview-zh.jpg)

## 第一次使用

需要一台运行 **macOS 13 或更高版本**的 Mac，以及 iPhone 导出的健康数据。应用不需要 AI 账号。没有 Mac 可看下方的[提示词用法](#使用提示词)。

### 1. 从 iPhone 导出数据

1. 如果使用 Apple Watch，先等当天记录同步到 iPhone。
2. 打开 **健康**，点「摘要」右上角的头像或姓名首字母。看不到「摘要」时可从「浏览」进入。
3. 选择 **导出所有健康数据**，完成后用隔空投送把 ZIP 发到 Mac。保留压缩包，放在可写的本机文件夹。[Apple 导出说明](https://support.apple.com/zh-cn/guide/iphone/iph5ede58c3d/ios)

> 两个 ZIP 用法不同。GitHub 下载的项目 ZIP **需要解压**。iPhone 导出的健康 ZIP **不要解压**，也不要提交到 GitHub。健康 ZIP 可能包含路线、身份信息和其他敏感记录。

### 2. 在 Mac 上打开应用

1. [下载项目](https://github.com/s531798749-commits/apple-fitness-year-in-review/archive/refs/heads/main.zip)，解压后打开项目文件夹。
2. 首次使用需要 Apple 命令行工具。已经安装 Xcode 或这些工具可跳过。打开「终端」，运行 `xcode-select --install`，按提示完成安装。[Apple 安装说明](https://developer.apple.com/documentation/xcode/installing-the-command-line-tools/)
3. 双击 **AppleFitness.command**。它会在本机编译并打开应用。以后可直接打开项目中 `build/AppleFitnessYear.app`。

如果双击无法启动，可打开「终端」，输入 `cd` 和一个空格，把解压后的项目文件夹拖进终端，按回车，再运行下面两行。只在信任并检查过的项目目录中运行。

```sh
make app
open build/AppleFitnessYear.app
```

### 3. 选择语言和音乐，生成视频

<p align="center"><img src="docs/app-zh.jpg" width="460" alt="Apple 健身年度报告窗口，依次选择语言、健康数据和背景音乐，然后生成两版视频"></p>

| 操作 | 说明 |
| --- | --- |
| 选择 **中文** 或 **English** | 同时设置界面、成片字幕和数据核对表的语言。默认中文。 |
| 点 **选择 ZIP…** | 选择 iPhone 导出的原始健康 ZIP。 |
| 可选 **选择配乐…** | 使用有权使用的本地音频或视频音轨。留空即可生成静音版。 |
| 点 **生成 1080p 和 4K 视频** | 保持应用运行，完成后点 **打开输出文件夹**。 |

输出在健康 ZIP 旁的新文件夹里。先看 `数据核对.txt` 或 `Report.txt`，再分享 MP4。1080p 为 H.264，4K 为 HEVC。想保留两种语言时，切换语言再导出一次。每次使用新文件夹，先前的成片会保留。

配乐从文件开头原速播放，无拼接或变速。视频结束前 4 秒渐出。较短的音乐只播放一次，渐出时长最多为音轨的一半，随后保持静音。

## 成片包括什么

- **身体变化**　展示体重、体脂率的首末实测值、日期和趋势。只有一天记录时不算变化，两项都没有则跳过这一页。
- **活动**　统计活动能量、最高消耗日和月度分布。优先用每日活动摘要，缺失日期从活动能量样本补充。
- **锻炼**　展示次数、时长、运动天数和日历。默认只计传统力量训练、爬坡（步行及跑步）、爬楼（楼梯及踏步机）、骑行。爬坡是分类名称，不代表实际坡度。组外训练从总数中排除，同组重叠训练合并。
- **站立**　展示估算步数和步行跑步距离。先计入手表记录，再按未覆盖时间补充其他来源。总公里数除以 42.195 得到等效全马数，仅作距离对比。

<details>
<summary>展开 16 格分镜图 · 全部为模拟数据</summary>

![模拟数据分镜图](docs/storyboard.jpg)

</details>

## 使用提示词

[通用中文提示词](docs/prompt.txt) 可以直接复制。也可以下载整个项目，用浏览器打开 `docs/prompt.html`，一次复制全文或分三段复制。希望输出英文时，在指令前加上「把片中所有文字和日期本地化为英文，计量单位保持公制」。

建议先用模拟数据试做。提供实际数据时优先用去标识的汇总。在线 AI 的隐私处理方式和视频制作能力各不相同。需要复用原动画时，在 Mac 上运行 `make share`，把生成的分享包中 04 号无字底片交给支持视频合成的工具。没有体重和体脂记录时，05 号片头用于替换底片的前 505 帧。分享包不含用户数据和音乐。

## 常见问题

**为什么只统计到今天？** 默认统计健康数据导出年份的 1 月 1 日至导出当天，最后一天只包括已同步记录。要生成往年报告，可在下方命令中指定年份。

**为什么训练次数和手表不同？** 同一个训练可能被多个来源记录。程序合并同组重叠时段，明细分钟按余数分配以对齐总时长。希望统计其他运动，可将 [src/config.h](src/config.h) 中的 `INCLUDE_OTHER_WORKOUTS` 改为 `1` 后重新编译，明细会追加「其他训练」。

**生成失败怎么办？** 确认选中的是健康原始 ZIP，文件夹可写、磁盘空间充足。先不选配乐重试。若仍失败，用下方 `check` 命令检查数据。反馈问题时只提供去除个人信息的错误提示。

## 本地试用与开发

命令在项目根目录执行。测试、模拟数据和制作分享包需要 Python 3，仅使用标准库。构建应用本身使用 macOS 自带框架和 Apple 命令行工具。

```sh
make test       # 运行自动化测试
make sample     # 生成 build/synthetic.zip，并打印模拟统计
make demo       # 用模拟数据生成两版静音视频
make share      # 生成 build/fitness-prompt-kit.zip
```

完成 `make sample` 后，可以用模拟 ZIP 试跑各个模式。替换为自己的文件时请保留路径引号。空字符串表示不配乐，年份为可选项。

```sh
build/Render "build/synthetic.zip" build check --lang zh
build/Render "build/synthetic.zip" build preview --lang en
build/Render "build/synthetic.zip" build render "" 2025 --lang en
```

`check` 只输出统计，`preview` 导出关键帧，`render` 生成视频。`full` 额外检查日期是否覆盖 12 月 31 日。片尾署名可在 [src/config.h](src/config.h) 中按语言修改后重新构建。请勿提交个人署名或健康原件。

[MIT 许可证](LICENSE) · 社区独立开发，与 Apple 公司无隶属关系。系统字体和符号由 macOS 在运行时提供。项目不含预置歌曲。
