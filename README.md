# Voice Rack

标准 64 位 VST3 插件容器，可用于任何支持 VST3 的 64 位宿主 —— Reaper、Studio One、Cubase、声核、Elgato Wave Link 等。一个实例 = 一条效果链，链内可串联插入插件、并行发送插件、末端再挂总线插件。

设计初衷：Elgato Wave Link 对同一个输入只能挂一条效果链，无法像其他宿主那样就同一路输入开多个效果轨。本插件为在单槽内实现完整调音链而生（Wave Link 自 3.0 起支持 VST3）。

A standard 64-bit VST3 plugin container usable in any VST3 host — Reaper, Studio One, Cubase, Audcore, Elgato Wave Link, etc. One instance = one effect chain: serial insert plugins, parallel send plugins, and a bus plugin at the end.

It was originally conceived for Elgato Wave Link, which cannot open multiple effect tracks like other hosts; the container packs a full chaining setup into a single slot. Wave Link has supported VST3 since 3.0, but the plugin has no host-specific dependency.

- 版本 / Version：`0.20`（VST3，Windows x64）——版本号规则与变更记录见 `VERSION.md`，更新摘要见 `更新日志.md`
- 授权 / License：**AGPLv3**（见 `LICENSE`）

---

## 下载与安装

### 下载成品包

从本仓库的 [Releases](https://github.com/ListenSongStudio/VoiceRack/releases) 页面下载 `VoiceRack-0.18-Win64.zip`（3.12 MB）。

### 一键安装（推荐）

1. 解压下载的 zip
2. 双击 **`install.bat`**
3. 弹出权限提示时点 **「是」**
4. 看到「安装完成！」即成功
5. **完全退出并重新打开宿主软件**，在插件列表搜索 **Voice Rack**

脚本会自动把插件装到系统 VST3 目录 `C:\Program Files\Common Files\VST3\`，无需手动找目录或复制文件。

> 若宿主当前未加载本插件（工程中未使用），覆盖后可在宿主中重新扫描插件即可生效。若宿主正在使用该插件，其插件文件会被锁定，必须先完全退出宿主再重开，否则无法覆盖。部分宿主仅刷新缓存而不重新读取插件文件，此类宿主仍需重启。

### 手动安装

如果不想运行脚本，也可以手动复制：

```
把整个 "Voice Rack.vst3" 文件夹
  复制到  C:\Program Files\Common Files\VST3\
```

注意三点：

- 复制的是**整个文件夹**，不是里面那个 `.vst3` 文件
- 文件夹里的 `VoiceRackScanner.exe` **必须一起复制** —— 它是插件菜单扫描第三方插件用的独立子进程，缺了它菜单无法扫描新插件
- 若宿主正在使用该插件，需完全退出后重开；未使用则重新扫描即可

### 卸载

删除 `C:\Program Files\Common Files\VST3\Voice Rack.vst3` 文件夹即可。

### 系统要求

- Windows 64 位
- 任意支持 VST3 的 64 位宿主；Wave Link 需 3.0 及以上

---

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
- 容器底部 IN / OUT 电平表，直接反映容器收到的输入与送出的输出

## 预设

预设保存整条效果链（各槽位的插件与参数），用一个独立文件存储，方便留存不同调音方案或分享给别人。

- **保存**：点第二行的预设下拉选单 → 「保存预设…」→ 输入名字（默认"我的链"）→ 存为一个 `.vrp` 文件
- **加载**：点下拉选单里已保存的预设名，即载入整条链；预设只存链，不改变当前窗口尺寸
- **导入**：点「导入预设…」→ 选择别人发给你的 `.vrp` 文件 → 存入本机预设列表；若名字重复会自动加序号（如 `我的链 (2)`）
- **删除**：点「删除当前预设」，直接删掉选单里显示的那个，不再让你选一次；效果链本身不受影响
- **存放位置**：`%APPDATA%\VoiceRack\Presets\`，文件格式为 `*.vrp`（Voice Rack preset）。可直接把这个文件夹里的 `.vrp` 文件拷给别人，对方用「导入预设…」加载
- **直接拷贝**：也可以把 `.vrp` 文件直接放进上面的 Presets 目录，下次打开预设下拉选单就会出现，无需导入、无需重启宿主。注意若文件名与已有预设相同会直接覆盖；「导入预设…」则会自动加序号避免覆盖

## 第三方插件兼容性

- 首次使用无需手动扫描：第一次点槽位装载插件时，容器会在后台自动扫描系统 VST3 目录，界面仍可正常操作；扫描时弹出进度窗显示当前正在扫描的插件名与进度，扫完自动关闭并弹出插件菜单。
- 插件装在非标准目录时：打开插件菜单点「扫描目录…」，可添加或移除自定义 VST3 文件夹；每次改动后自动重新扫描。
- 只扫自己的插件目录时：在同一子菜单勾选「仅扫描自定义目录」，容器将不再扫描系统默认的 VST3 文件夹，只扫描你添加的目录。开启前需至少添加一个自定义目录；关闭后恢复扫描系统目录。切换后自动重新扫描。此模式下 Waves 枚举项不显示。
- 扫描在独立子进程中逐个插件进行；扫描结果作为插件清单缓存后，打开菜单只读取清单里的名字，不再加载第三方插件本体，所以是秒开。
- 单个插件扫描失败（崩溃或超时）只影响它自己，会记入插件菜单底部的「查看 N 个无法扫描的插件」。这**不是永久黑名单**：点「重新扫描 VST3 列表…」即可全部重试；插件修复或重装后重新扫描，就能正常加载。
- **Waves**：`WaveShell1-VST3*.vst3` 只是外壳，真正的插件存放在另外的 Waves 插件文件夹里，需看到真实宿主上下文才会枚举。首次使用时和 Waves 升级后，插件菜单底部出现「扫描 Waves 插件…」，点一次即可枚举，结果缓存后该项自动隐藏；枚举出的插件可正常加载。

## 已知限制

- 子插件参数不暴露给宿主自动化
- 不做负延迟补偿：子插件有延迟时整链原样继承

## 并发安全

音频线程渲染时，行表的增删、排序、开关、装载/卸载插件全部在 `renderLock` 内完成，因此插件不会被“正在渲染时销毁”。回归测试 `8h` 会一边持续渲染（15360 个块），一边连续做排序 / 开关 / 删除 / 重装，断言音频不中断、槽位最终可用。

---

## 从源码构建

需要 MSVC 2022 BuildTools（14.44.35207）、Windows SDK 10.0.26100.0、CMake ≥ 3.24、Ninja。JUCE 8.0.8 已 vendored 在 `vendor/JUCE`，无需联网。

```bash
# Debug
./build.sh Debug

# 打包（Release）：必须带 --bump，脚本会先升版本再编译
./build.sh Release --bump
```

版本号唯一来源是 `CMakeLists.txt` 的 `project(VoiceRack VERSION x.y)`，界面标题栏读宏显示；规则与逐项记录见 `VERSION.md`。

产物：

```
build-release/VoiceRack_artefacts/Release/VST3/Voice Rack.vst3
```

`VoiceRackScanner.exe` 会被自动复制进 VST3 bundle。它是**独立的插件扫描进程**：每个插件单独起一个子进程，某个插件崩溃或卡死只影响它自己，不会带崩宿主。

## 测试

```bash
./build-release/VoiceRackTests_artefacts/Release/VoiceRackTests.exe
```

覆盖：空容器 bit-exact 直通、三区默认槽位、串行增益、开关、排序、删除语义、干湿求和、发送量 −∞、三区状态序列化、旧工程补齐、真实 VST3 加载与状态还原、单声道宿主兼容（Wave Link 麦克风为单声道，容器内部升为立体声处理再折回）。

离屏界面截图（无需宿主）：

```bash
VoiceRackTests.exe --snapshot out.png           # 默认空界面
VoiceRackTests.exe --snapshot out.png filled    # 插入区填插件
VoiceRackTests.exe --snapshot out.png sends     # 三区都填
VoiceRackTests.exe --snapshot out.png contact   # 联系作者卡片
```

## 第三方

见 `THIRD-PARTY.md`。
