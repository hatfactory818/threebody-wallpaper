# 这是 AI 写的，可能有错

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
- GNOME Shell 扩展脚手架已拆分到[独立仓库](https://github.com/hatfactory818/gnome-extension-GL-wallpaper-engine)。

**目录结构**
- `engine/`：C++ 物理引擎、SDL/OpenGL 渲染器与测试。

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
GNOME Shell 扩展脚手架现位于[独立项目](https://github.com/hatfactory818/gnome-extension-GL-wallpaper-engine)中，目前还没有把渲染器接入 GNOME Shell 的桌面背景层。现成的 [Hanabi](https://github.com/jeffshee/gnome-ext-hanabi) 可播放视频壁纸，但不能直接托管当前 SDL/OpenGL 引擎；若复用它，仍需要额外的适配方式。

桌面集成必须保留桌面图标和右键菜单，普通置顶或置底窗口不能视为完整实现。  
**Windows 和 macOS**  
核心物理引擎和轨道渲染接口不依赖 GNOME。Windows 和 macOS 的原生壁纸宿主后续通过 `DesktopHost` 接入。  
