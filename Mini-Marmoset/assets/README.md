# 共享资源

此目录用于各实验共用的模型、材质贴图和 HDR 环境，保留来源与许可证说明。`icons/` 保存应用图标，说明见 `icons/README.md`。

## 已下载资产与许可

- `models/pbr_model.obj`：经典 Utah Teapot（含 `v` / `vt` / `vn` 与 992 三角形面），来源 `https://github.com/kevinroast/phoria.js`（`teapot.obj`），BSD 3-Clause 许可（Copyright (c) 2013, Kevin Roast）。
- `materials/pbr/{albedo,normal,metallic,roughness,ao}.png`：1024 × 1024 16-bit PBR 贴图集（`rusty_metal_04`，法线采用 OpenGL `nor_gl` 规范），来源 `https://polyhaven.com/a/rusty_metal_04`，CC0 公共领域许可。
- `environments/studio.hdr`：4096 × 2048 Radiance RGBE 4K 开阔天空 HDR 环境贴图（`kloppenheim_06_puresky`），来源 `https://polyhaven.com/a/kloppenheim_06_puresky`，CC0 公共领域许可。

## 替换约定

直接用同名文件替换上述路径下的 `.obj`、贴图（支持 `.png/.jpg/.jpeg/.bmp`）或 `.hdr` 即可切换场景资源；若文件缺失，PBR 模块会自动回退至程序化几何、贴图与 HDR 环境。
