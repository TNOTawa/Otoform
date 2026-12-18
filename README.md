<p align="center">
  <img src="icons/otoform-v.svg" width="104" height="104" alt="Otoform 轮椅与 V 形采样波标志">
</p>

<h1 align="center">Otoform</h1>

<p align="center"><strong>把一个字弹成一段旋律</strong></p>
<p align="center">面向音 MAD 的免费采样器 · v1.1.0 · Windows x64 · VST3 · 中文 / English · 完全离线</p>

<p align="center">
  <a href="https://github.com/TNOTawa/Otoform/releases/latest"><strong>下载 Windows 版</strong></a>　·　
  <a href="#安装和第一次发声">安装</a>　·　
  <a href="#用重叠音符画滑音">滑音怎么画</a>　·　
  <a href="#english">English</a>
</p>

> [!IMPORTANT]
> **重要事项**
> Otoform 在上游源码基础上的全部改动均由 GPT 6.3 Astra 以「许愿式」生成。**仅保证基础功能可用。**

在 REAPER 里切好一个字，选中它，点 **获取选中片段**。现在就能在钢琴卷帘里写旋律了。想让短音拖长，打开循环。想让素材自带的弯音更夸张，拧大「起伏增强」。

![Otoform 中文主界面，载入 OTTO 唢呐采样，开启三声齐奏与循环交叉淡化](docs/images/otoform-main.png)

*图中使用约 0.31 秒的 OTTO 唢呐采样。波形上的两条曲线标出循环交叉淡化的位置。*

**v1.1.0 改变了滑音的回放方式。** 滑到目标后会保持音高。旧工程也按新规则播放。要还原原先的自动折返，把原滑音缩短一半，再在后半段画一条滑回原音的滑音。

**多音播放线。** 在波形或频谱里弹和弦，每个发声的音符都有自己的播放线。开启「保持时长」时，重合的线会稍微错开。同一个音符的齐奏共用一根线。

## 安装和第一次发声

1. 在 [Releases](https://github.com/TNOTawa/Otoform/releases/latest) 下载 `Otoform-1.1.0-win64.zip` 并解压。把 `Otoform.vst3` 放到 `%LOCALAPPDATA%\Programs\Common\VST3`。如果文件夹不存在，先新建它。
2. 打开 REAPER，在轨道的 FX 窗口搜索 **Otoform**。找不到时，在「首选项 → 插件 → VST」检查扫描路径并重新扫描。
3. 选中一个音频片段，点 **获取选中片段**。也可以把 WAV 或 FLAC 文件拖进波形区。按住「试听」就能听到声音。
4. 在同一轨新建 MIDI 片段，画几个音符。点左上角 Logo 可以切换语言和界面大小。

可以先打开下载包里的 `Slide.rpp` 听两秒钟的滑音示例。工程内置合成测试音，截图中的 OTTO 素材仅用于演示。

## 用重叠音符画滑音

在 MIDI 编辑器打开「动作列表」，确认分区为 **MIDI 编辑器**。选择「新建动作 → 加载 ReaScript」，载入 [Otoform - Toggle slide.lua](reaper/Otoform%20-%20Toggle%20slide.lua)，给它分配一个空闲的键，例如 **B**。

先画一个四拍的 C，再在它上方画一个短 E。只选短 E，按下绑定的键。短音会控制正在发声的 C，不会再触发一次字头。

| 短音怎么画 | 听到的变化 |
| --- | --- |
| 第二拍画一拍 E 滑音 | 用一拍从 C 滑到 E，保持在 E |
| 第四拍再画半拍 C 滑音，与长 C 同一行 | 从 E 用半拍滑回 C |
| 滑音右端超过长音结尾 | 长音结束时停止滑动，尾音保持当时的音高 |

每条滑音都从当时的音高出发，长度就是滑到目标所需的时间。上下滑都一样。画回原音时，可以先在空白行画短音，切换到第 16 通道，再上下拖到原音那一行。

> [!TIP]
> **一眼看出哪个音符是滑音**
> 在 REAPER 的 MIDI 编辑器里，把 **颜色映射** 改为 **通道**（Color → Channel）。普通音符用第 1 通道，滑音用第 16 通道。选中短音按快捷键，颜色就会跟着变。

再按一次快捷键就能切回普通音符。也可以直接把短音改到第 16 通道。

## 从素材开始调声音

| 想要的效果 | 试试这些控件 |
| --- | --- |
| 把一个短字一直唱下去 | 打开「循环」，按住 Shift 在波形上拖动循环边界。接缝明显时，把「交叉淡化」调到 10–30 毫秒 |
| 升调后保持字长 | 打开「保持时长」，用「速度」单独调整长短。想保留人声的厚度，再打开「锁共振峰」 |
| 保留或改变原声的语气 | 「音高拉直」减少原有起伏，「起伏增强」最多把剩余起伏加倍。后来画的 MIDI 滑音依然生效 |
| 修正自动识别的原调 | 用「原调」调基准，点「音高编辑」查看频谱，左键重画局部音高，右键擦除。重新识别会覆盖手动修正和循环点 |
| 让声音更厚 | 调「齐奏」「失谐」「宽度」。A、B、C 三层可分别载入素材，同键叠加 |
| 做出反复搓动的效果 | 把右侧的 LFO 拖到「播放位置」或「循环长度」，再调节幅度。也可以调制共振峰和交叉淡化 |

![OTTO 采样的频谱与可编辑音高线](docs/images/otoform-pitch.png)

从顶部的预设菜单保存 `.otoform` 文件。样本、手动画过的音高线、调制和效果设置会一起保存，方便换工程继续用。

## 使用范围

当前发布 Windows x64 VST3，使用支持 SSE4.1 的处理器和 OpenGL 3.2 图形环境。已在 REAPER 7.76 上测试。其他 VST3 宿主可尝试文件导入，直接获取片段和重叠滑音依赖 REAPER。建议把 MIDI 和插件放在同一轨。跨轨发送、循环展开的 MIDI 与现场输入暂未覆盖。

降噪使用轻量噪声门。混合人声、气声和大跨度移调可能需要手动修正。插件本地运行，无需登录或下载模型。

## English

> All Otoform changes to the upstream code were generated through natural-language requests to GPT 6.3 Astra. Only basic functionality is guaranteed.

Otoform is a free offline VST3 sampler for Windows x64. [Download the latest build](https://github.com/TNOTawa/Otoform/releases/latest), extract the ZIP and copy `Otoform.vst3` to `%LOCALAPPDATA%\Programs\Common\VST3`. Rescan in your host and click the top-left logo to select **English**.

Each sounding note has its own playhead in the waveform and pitch editor. Unison voices share one playhead per note.

Drag a sample into the waveform, or select an audio item in REAPER and click **GET ITEM**. Enable **LOOP** and adjust **X-FADE** to smooth the seam. **FLATTEN** reduces pitch movement in the recording. **ENHANCE** exaggerates it.

In REAPER's MIDI editor, load the included Lua script from the Actions list and assign a free key. Draw a short note overlapping a held note on the instrument track. Select only the short note and run the action. The slide takes its full length to reach the target pitch, then holds it. To return, place another slide on the held note's pitch. If the held note ends mid-slide, the release keeps the pitch reached at that point. The action toggles between channels 1 and 16. Set **Color → Channel** in the MIDI editor to tell slide notes apart at a glance.

<details>
<summary>View the English interface</summary>

![Otoform sampler with the OTTO sample loaded](docs/images/otoform-en.png)

</details>

## 从源码构建

用 64 位 MinGW-w64 G++、CMake 和 Ninja 在仓库根目录执行。发布版使用 G++ 15.2 构建。

```powershell
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=g++
cmake --build build --target Otoform -j 6
```

生成的文件是 `build/Otoform.vst3`。仓库保留了上游的其他平台工程，当前 Otoform 发布使用根目录的 CMake 配置。

## 来源与许可

Otoform 由 [TNOTawa](https://github.com/TNOTawa) 在 [Matt Tytel 的 Vital 源码](https://github.com/mtytel/vital) 基础上独立开发。感谢原作者和贡献者提供的调制系统、效果器与界面框架。

本项目按 [GNU GPL v3](LICENSE) 发布。第三方组件保留各自的许可和版权声明。上游官方预设与在线服务不包含在发行包内。
