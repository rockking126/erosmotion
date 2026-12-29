# 历史资料

这些文件用于追溯早期试配，不能视为 V0.19 的完整可打印版本。

- `plates/` 保留旧版整盘，其中包括已废弃的电子安装件和机架。
- 从历史盘提取的选定 STL 位于 `models/reference/`。运行 `python3 tools/extract_reference_meshes.py` 可重新生成。脚本保持原打印朝向并将各件平移至原点。
- `firmware/` 是早期单电机开环试验程序。编译和运行未经验证，缺少硬件限流。接电前须独立审查。
