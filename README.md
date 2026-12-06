# Voice Rack

VST3 插件容器，面向 **Elgato Wave Link 3.5** 的实时调音场景。一个实例 = 一条效果链，
链内可串联插入插件、并行发送插件、末端再挂总线插件。

A VST3 plugin container for real-time audio chaining in **Elgato Wave Link 3.5**.
One instance = one effect chain: serial insert plugins, parallel send plugins, and a bus plugin at the end.

- 版本 / Version：`0.18`（VST3，Windows x64）——版本号规则与变更记录见 `VERSION.md`
- 授权 / License：**AGPLv3**（见 `LICENSE`）

## 信号流

```
麦克风输入
  → 插入链（串行，默认 5 槽，无限扩展）
  → 主链末端单点取副本
       ├─ dry（0 dB，经插入链处理后的直通支路）
       └─ 各发送槽（发送量 −∞…0 dB，插件约定 100% wet）
  → 求和
  → 总线链（默认 1 槽，可装载限幅器等）
  → 宿主输出
```

- 容器本身零延迟；上报延迟 = `max(插入链延迟和, 各发送支路延迟)`，较短支路内部补延迟对齐
- 不做参数自动化转发；槽开关与发送量只存内部状态
- 宿主禁用本插件 = 整链静默，重新启用完全恢复

## 界面

- 三区：插入 · INSERT / 发送 · SEND / 总线 · BUS，各区独立滚动
- 默认空槽位 5 / 2 / 1，每区都可无限添加
- 槽行按钮：`×` 删除 → 调参 → `›` 替换
- 调参由容器弹独立浮窗加载子插件原生界面（宿主看不到容器内部插件，无法代开）
- 区头拖动：两条分隔线调整相邻两区高度比例，总高不变
- 区头形状：主窗口外框为直角，内部控件保留圆角
- 八向缩放：最小 220×280，最大宽 360
- 标题栏：logo + `Voice Rack-<版本>` + 「联系作者」
- 第二行：预设下拉选单（整行一条控件）
- 下拉里：预设列表 + 保存预设… / 导入预设… / 删除当前预设
- 「删除当前预设」直接删掉选单里显示的那个，不弹二级列表；链本身不受影响
- 预设文件：`*.vrp`（Voice Rack preset），独立文件，可拷给别人导入
- 保存位置：`%APPDATA%/VoiceRack/Presets/`
- 容器底部 IN / OUT 电平表，直接反映容器收到的输入与送出的输出

## 构建

需要 MSVC 2022 BuildTools（14.44.35207）、Windows SDK 10.0.26100.0、CMake ≥ 3.24、Ninja。
JUCE 8.0.8 已 vendored 在 `vendor/JUCE`，无需联网。

```bash
# Debug
./build.sh Debug

# 打包（Release）：必须带 --bump，脚本会先升版本再编译
./build.sh Release --bump
```

版本号唯一来源是 `CMakeLists.txt` 的 `project(VoiceRack VERSION x.y)`，
界面标题栏读宏显示；规则与逐项记录见 `VERSION.md`。

产物：

```
build-release/VoiceRack_artefacts/Release/VST3/Voice Rack.vst3
```

`VoiceRackScanner.exe` 会被自动复制进 VST3 bundle。它是**独立的插件扫描进程**：
每个插件单独起一个子进程，某个插件崩溃或卡死只影响它自己，不会带崩宿主。

## 安装

```bash
cp -r "build-release/VoiceRack_artefacts/Release/VST3/Voice Rack.vst3" \
      "C:/Program Files/Common Files/VST3/"
```

安装后在 Wave Link 中添加效果 → 搜索 **Voice Rack**。

## 测试

```bash
./build-release/VoiceRackTests_artefacts/Release/VoiceRackTests.exe
```

覆盖：空容器 bit-exact 直通、三区默认槽位、串行增益、开关、排序、删除语义、
干湿求和、发送量 −∞、三区状态序列化、旧工程补齐、真实 VST3 加载与状态还原、
单声道宿主兼容（Wave Link 麦克风为单声道，容器内部升为立体声处理再折回）。

离屏界面截图（无需宿主）：

```bash
VoiceRackTests.exe --snapshot out.png           # 默认空界面
VoiceRackTests.exe --snapshot out.png filled    # 插入区填插件
VoiceRackTests.exe --snapshot out.png sends     # 三区都填
VoiceRackTests.exe --snapshot out.png contact   # 联系作者卡片
```

## 已知限制

- **Waves**：`WaveShell1-VST3*.vst3` 是外壳，只有看到真实宿主上下文才会枚举自己，
  所以子进程扫描拿不到它的插件。处理方式：
  首次（或 Waves 升级后）插件菜单底部会出现「扫描 Waves 插件…」，点一次即在宿主进程内
  枚举，结果缓存下来后菜单项自动隐藏。若上一次枚举把宿主带崩，该项会变成
  「上次枚举 Waves 导致宿主崩溃，已停用」并停止再次提供。

  枚举出来的插件可以正常加载。`WaveShell` 收到宿主上下文后会重排内部类索引，
  旧版 JUCE 因此会实例化出错误产品（名字对、界面是另一个）——已在
  `vendor/JUCE` 中移植上游补丁 `3fa28d0` 修复，详见 `THIRD-PARTY.md`。
- 少数壳类插件在本机测试进程中会在 `processBlock` 期间崩溃（如 StudioVerse 自身扫描时），
  容器的行编辑已全量持音频锁，不会导致插件在渲染中被销毁；若仍崩溃请提供复现步骤。
- `Slate Digital/Fresh Air.vst3` 加载超时（> 15 s），扫描时跳过
- 子插件参数不暴露给宿主自动化
- 不做负延迟补偿：子插件有延迟时整链原样继承

## 并发安全

音频线程渲染时，行表的增删、排序、开关、装载/卸载插件全部在 `renderLock` 内完成，
因此插件不会被“正在渲染时销毁”。回归测试 `8h` 会一边持续渲染（15360 个块），
一边连续做排序 / 开关 / 删除 / 重装，断言音频不中断、槽位最终可用。

## 第三方

见 `THIRD-PARTY.md`。