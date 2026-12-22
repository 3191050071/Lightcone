# 光锥的资料与署名

## 星空数据

星空使用 [NASA Scientific Visualization Studio 的 Deep Star Maps 2020](https://science.nasa.gov/svs/deep-star-maps-2020/)（条目 4851）中的两张银道坐标线性 EXR。鸣谢 **NASA/Goddard Space Flight Center Scientific Visualization Studio**。原页面将 Ernie Wright（USRA）列为动画制作者，技术支持来自 Laurence Schuler 和 Ian Jones。来源所用的主要星表包括 Hipparcos-2、Tycho-2 和 Gaia DR2。

| 文件 | 在光锥中的用途 | 下载时的 SHA-256 |
| --- | --- | --- |
| [hiptyc_2020_4k_gal.exr](https://assets.science.nasa.gov/content/dam/science/cds/svs/a000000/a004800/a004851/hiptyc_2020_4k_gal.exr) | 从栅格亮星层提取 263,806 个局部亮度峰 | 7ddcebdd7f29815a32dffc62b57223adc351a0b3ae6badba38748e13a648892e |
| [milkyway_2020_4k_gal.exr](https://assets.science.nasa.gov/content/dam/science/cds/svs/a000000/a004800/a004851/milkyway_2020_4k_gal.exr) | 独立采样的弥散银河背景 | fad63b36aa632c691d521cd9d8b828de9d29b4c2784276eec44e54c6cb159a49 |

程序使用自行转换的二进制文件 data/sky.lc。银河层经过亮度对数量化和色度压缩。亮星层保存局部峰的位置、亮度与色调，渲染时重建点扩散函数。亮度峰数量不能直接当成已辨认的恒星数。画面经过旋转、引力偏折、色调映射和艺术调整。光环展开图还会对亮星通量进行各向异性过滤。

这张地球视角的星空用于说明透镜成像。程序没有复原具体黑洞周围的恒星分布。项目独立制作，与 NASA 无隶属或认可关系。有关原始素材的使用和署名可查阅 [NASA 媒体使用说明](https://www.nasa.gov/nasa-brand-center/images-and-media/)。

## 物理背景

- S. E. Gralla 与 A. Lupsasca，[The Null Geodesics of the Kerr Exterior](https://arxiv.org/abs/1910.12881)，Physical Review D 101, 044032 (2020)。用于核对 Kerr 光线的分离运动、势函数和参数约定。
- S. E. Gralla 与 A. Lupsasca，[Lensing by Kerr Black Holes](https://arxiv.org/abs/1910.12873)，Physical Review D 101, 044031 (2020)。多重成像、临界曲线附近的时间延迟和方位偏移。
- M. D. Johnson 等，[Universal Interferometric Signatures of a Black Hole's Photon Ring](https://arxiv.org/abs/1907.04329)。光子环的高阶像与指数变窄的结构。程序展示的是理想化光源球的几何映射，未生成干涉仪观测数据。
- [IAU 2015 Resolution B3](https://arxiv.org/abs/1510.07674) 给出标称太阳质量参数。这里采用 GM☉ = 1.3271244 × 10²⁰ m³/s² 和 c = 299792458 m/s。计时换算直接使用 GM☉ / c³。

- A. J. S. Hamilton 与 J. P. Lisle，[The River Model of Black Holes](https://arxiv.org/abs/gr-qc/0411060)。自由落体局部标架和穿越黑洞视界的坐标描述。
- Z. Chang 与 Q.-H. Zhu，[Black hole shadow in the view of freely falling observers](https://arxiv.org/abs/1911.02190)。用于核对静止于无穷远后开始径向下落的观察者，在 Schwarzschild 视界处测得的阴影角半径。

关于本实现的变量、简化和验证方法，见 [原理](原理.md) 与 [数值验证](数值验证.md)。

## 程序与媒体

C++ 求解器、着色器、镜头、三维图、界面和合成声音均由本项目代码产生。示例短片 Trefoil.mp4 展示旋转的三叶结，使用参数曲线、三维距离查询和程序化照明。该段没有使用星图。主短片使用同一套光线渲染器、专门的分镜脚本与合成配乐。《回信》使用径向自由落体相机。它的原始旋律、发射信号和接收波形均由本项目生成。两部影片和壁纸使用了上述星空数据。

Windows 图像、声音和影片读写分别通过 WIC、waveOut 和 Media Foundation 完成。实现所参考的接口说明包括 [本地字节流读取](https://learn.microsoft.com/en-us/windows/win32/api/mfreadwrite/nf-mfreadwrite-mfcreatesourcereaderfrombytestream)、[视频处理](https://learn.microsoft.com/en-us/windows/win32/medfound/mf-source-reader-enable-advanced-video-processing)、[旋转元数据](https://learn.microsoft.com/en-us/windows/win32/medfound/mf-mt-video-rotation)、[缓冲区行距](https://learn.microsoft.com/en-us/windows/win32/api/mfobjects/nf-mfobjects-imf2dbuffer-lock2d)、[视频写入](https://learn.microsoft.com/en-us/windows/win32/medfound/tutorial--using-the-sink-writer-to-encode-video)、[H.264 编码](https://learn.microsoft.com/en-us/windows/win32/medfound/h-264-video-encoder)、[解码本地音频](https://learn.microsoft.com/en-us/windows/win32/medfound/tutorial--decoding-audio) 和 [AAC 编码](https://learn.microsoft.com/en-us/windows/win32/medfound/aac-encoder)。

可选开发流程使用 NumPy、OpenEXR、mpmath 和 FFmpeg。软件包不附带这些第三方二进制，也不要求使用者安装这些开发工具。主短片的离线制片脚本调用 FFmpeg 编码，应用内的「拍片」由 Windows 本地编码器完成。

