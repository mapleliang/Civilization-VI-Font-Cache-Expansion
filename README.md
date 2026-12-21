# Civilization-VI-Font-Cache-Expansion
An unofficial Civilization VI patch that quadruples the glyph cache capacity to mitigate text flickering, missing characters, and rendering stutters, particularly for CJK languages and high-DPI displays.
Civ6 Font Cache Fix 是一个针对《席德·梅尔的文明 VI》的非官方字体渲染修复补丁，旨在解决中文等复杂字符集语言在高分辨率、高 UI 缩放比例下出现的文字闪烁、缺失及渲染卡顿问题。
技术原理
通过 NVIDIA Nsight Graphics 捕获 GPU 渲染指令，并使用 Ghidra 对游戏引擎进行逆向分析，我们发现游戏内部使用固定尺寸的字形纹理缓存（Glyph Atlas），在大量不同字形同时出现时容易达到容量上限。

本项目通过修改字体缓存初始化参数，扩大字形纹理及其配套空间分配器的容量。
技术指标	原版	补丁版
字形纹理尺寸	2048²	4096²
缓存面积	1×	4×
纹理数据量	15.75 MiB	63 MiB
测试场景缓存占用率	96–100%	23–30%
修改字节数	—	2
项目特点
- 无需替换字体文件。
- 无需修改游戏资源和 UI 布局。
- 保留原有字体渲染算法。
- 支持自动备份及还原。
- 额外纹理数据量约 47.25 MiB。
- 不涉及游戏规则及存档格式修改。
当前测试状态
- DirectX 12：初步测试通过。
- DirectX 11：尚未验证。
- 简体中文：初步测试中未再出现文字闪烁。
- 其他语言：理论上可能受益，尚待验证。
- 性能表现：部分测试者反馈流畅度有所改善，尚未进行量化基准测试。
