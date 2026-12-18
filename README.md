<p align="center">
  <img src="icons/otoform-v.svg" width="104" height="104" alt="Otoform">
</p>

<h1 align="center">Otoform</h1>

<p align="center">音 MAD 采样器 · Windows x64 VST3 · 免费离线 · 中文 / English</p>

<p align="center">
  <a href="https://github.com/TNOTawa/Otoform/releases/latest">下载 Windows 版</a> ·
  <a href="#安装与使用">安装与使用</a> ·
  <a href="#功能">功能</a> ·
  <a href="#english">English</a>
</p>

在 REAPER 里选中一个字，点「获取选中片段」，就能用这个字弹旋律、写和弦。

![Otoform 中文界面](docs/images/otoform-main.png)

## 安装与使用

1. 解压下载包，把 `Otoform.vst3` 放到 `%LOCALAPPDATA%\Programs\Common\VST3`。
2. 在 REAPER 轨道的 FX 窗口里添加 Otoform。搜不到时，打开「首选项 → 插件 → VST」重新扫描。
3. 获取选中的音频片段，或把 WAV、FLAC 文件拖进波形区。在插件所在轨道画 MIDI 音符。

点左上角的标志切换语言和界面大小。下载包里有示例工程 `Slide.rpp` 和试听音频 `Slide.wav`。

## 功能

| 功能 | 用法 |
| --- | --- |
| 采样 | 在波形上拖动起止点，按住「试听」听效果。支持倒放和降噪。 |
| 播放线 | 在波形和频谱上查看各音符的播放位置。 |
| 循环 | 按住 Shift 拖动循环边界，用「交叉淡化」平滑接缝。 |
| 变调 | 用「保持时长」固定字长，用「速度」调整播放速度。共振峰可锁定或偏移。 |
| 音高编辑 | 调整「原调」，在频谱上用左键重画音高线，右键擦除。重新识别会覆盖手动修正和循环点。 |
| 音高起伏 | 用「音高拉直」减小原声起伏，用「起伏增强」放大起伏。 |
| 滑音 | 在长音上叠一条第 16 通道的短音。短音长度决定滑到目标的时间，到达后保持音高。回滑时在原音那一行再画一条。 |
| 叠音与齐奏 | A、B、C 三层可分别加载采样，调整齐奏、失谐和宽度。 |
| 调制 | 把 LFO 拖到播放位置、循环长度或共振峰等旋钮上。 |
| 预设 | 从顶部菜单保存 `.otoform` 文件，包含采样、音高线、调制和效果设置。 |

![频谱与音高线](docs/images/otoform-pitch.png)

## MIDI 编辑器设置

在 REAPER 的 MIDI 编辑器中打开「动作列表 → 新建动作 → 加载 ReaScript」，选择 [Otoform - Toggle slide.lua](reaper/Otoform%20-%20Toggle%20slide.lua)，绑定空闲键（如 B）。

选中短音，按快捷键在普通音符（通道 1）和滑音（通道 16）之间切换。将「颜色映射」设为「通道」即可区分两者。

## 兼容性

需要 Windows x64、SSE4.1 和 OpenGL 3.2。已在 REAPER 7.76 测试。获取选中片段和滑音依赖 REAPER。滑音支持同轨 MIDI 片段，跨轨发送、循环展开和现场输入尚未覆盖。

## English

Otoform is a free offline VST3 sampler for Windows x64.

1. [Download the ZIP](https://github.com/TNOTawa/Otoform/releases/latest) and copy `Otoform.vst3` to `%LOCALAPPDATA%\Programs\Common\VST3`.
2. Add Otoform to a REAPER track. Click the top-left logo to select English.
3. Drag in a sample or select an audio item and click GET ITEM. Write MIDI notes on the same track.

For slides, load `Otoform - Toggle slide.lua` in the MIDI editor’s Actions list and assign a key. Use it to switch selected notes between channels 1 and 16. A channel 16 note sets the target pitch and slide time. To slide back, add another at the original pitch.

<details>
<summary>English interface</summary>

![Otoform in English](docs/images/otoform-en.png)

</details>

## 从源码构建

在仓库根目录用 MinGW-w64 G++、CMake 和 Ninja 构建 Windows x64 插件。

```powershell
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=g++
cmake --build build --target Otoform -j 6
```

输出文件为 `build/Otoform.vst3`。

## 来源与许可

[TNOTawa](https://github.com/TNOTawa) 基于 [Matt Tytel 的 Vital](https://github.com/mtytel/vital) 开发了 Otoform。对上游源码的改动由 GPT 6.3 Astra 根据自然语言指令生成。仅保证基础功能可用。

本项目按 [GNU GPL v3](LICENSE) 发布。第三方组件保留各自的许可和版权声明。
