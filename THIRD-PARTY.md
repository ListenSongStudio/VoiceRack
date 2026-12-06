# 第三方组件声明

本项目按 **AGPLv3** 发布（见 `LICENSE`）。以下组件随源码或二进制分发。

## JUCE 8.0.8

- 用途：插件框架、GUI、音频处理、VST3 宿主端（`AudioPluginFormatManager` / `VST3PluginFormat` / `AudioProcessorGraph`）
- 位置：`vendor/JUCE`
- 授权：AGPLv3（本项目采用的开源路径）或 JUCE 商业授权，二选一
- 版权：Raw Material Software Limited
- 说明：本项目不修改 JUCE 源码；`vendor/JUCE` 保留其原始 `.git` 元数据以便追溯版本

## VST3 SDK

- 用途：VST3 插件与宿主端接口
- 位置：`vendor/JUCE/modules/juce_audio_processors/format_types/VST3_SDK`
- 授权：Steinberg VST3 License（随 JUCE 一并分发）
- 版权：Steinberg Media Technologies GmbH

## pluginval（仅开发期工具，不随插件分发）

- 用途：插件严格模式验证
- 位置：构建机上独立安装，不进入 VST3 bundle

## 二维码素材

联系作者卡片中的二维码为**定稿素材**（`src/res/QRResource.h`，来自
《聆歌通用界面设计规范 v6》`tpl-author` 模板），按原样渲染：
不生成、不重绘、不重采样。

## 字体

界面使用系统字体 `Microsoft YaHei UI`（Windows 内置），不内嵌任何字体文件。
## 本地对 JUCE 的修改

JUCE 8.0.8 保持原样，仅打一个上游补丁（AGPLv3 允许修改，修改内容公开在此）：

- 文件：`vendor/JUCE/modules/juce_audio_processors/format_types/juce_VST3PluginFormat.cpp`
- 内容：`VST3ModuleHandle::create()` 在匹配类之前先对工厂调用 `setHostContext()`；
  `createVST3Instance()` 先建 host context 再解析类索引
- 对应上游提交：`juce-framework/JUCE@3fa28d0a14f1be97d49603c710afaa6b9b900cdb`
  （"VST3 Host: Set host context on the factory before matching class indices"）
- 原因：WaveShell 这类 shell 插件在收到 host context 时会追加自身的编辑控制器类，
  类索引整体位移；先按旧索引匹配、再设置 context 实例化，就会加载到错误的产品。
