**Three Body Wallpaper(未完工)**  
三体动态壁纸引擎。  
**当前功能**  
- 使用自适应 Dormand-Prince 5(4) 三体积分器。  
- 使用经典等质量三体“8 字”周期解，减少随机初始条件导致的恒星逃逸。  
- 周期约为 6.3259 个模拟时间单位。  
- 以 30 个模拟秒为一批渐进预计算轨道缓存，按 24 Hz 渲染帧率采样，并从上一段末态继续演化。  
- 渲染线程与物理计算线程分离。  
- 使用 SDL2 和 OpenGL 显示三颗带柔和圆形贴图的恒星，不绘制轨迹线。  
- 固定相机位于黄道面上方，透视投影按恒星距离调整大小，避免自动缩放掩盖运动。  
- 演示按自然速度播放模拟。  
- 提供跨平台 `DesktopHost` 接口。  
- 包含 GNOME Shell 扩展元数据和生命周期脚手架。  
**构建**  
```  
cmake -S . -B build  
 cmake --build build -j  
 ctest --test-dir build --output-on-failure  
 ./build/three_body_wallpaper  
   
```  
项目依赖：  
- C++20 编译器  
- CMake  
- SDL2  
- libepoxy  
**使用**  
按 `Escape` 或关闭窗口退出独立渲染器。轨道坐标按 24 Hz 采样，渲染按相同目标帧率播放并在帧间插值；相机角度固定在黄道面上方。  
**GNOME Shell**  
GNOME 扩展文件位于 `gnome-shell-extension/`。当前主要提供扩展元数据和宿主生命周期脚手架，还没有把渲染器直接嵌入 GNOME Shell 的桌面背景层。  
桌面集成必须保留桌面图标和右键菜单，普通置顶或置底窗口不能视为完整实现。  
**Windows 和 macOS**  
核心物理引擎和轨道渲染接口不依赖 GNOME。Windows 和 macOS 的原生壁纸宿主后续通过 `DesktopHost` 接入。  
