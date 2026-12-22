#pragma once
#include "engine.hpp"
namespace lc{
inline void Desk::showPanel(){
    float x=width-408,w=374,t=85,b=height-133;
    Rect r{x,t,w,b-t};
    cv.fill(r,hex(0x091018,.963f),16);
    cv.edge(r,frost(.20f),1.f,16);
    expose(r,Sheet);
    cv.text(L"观测参数",x+27,t+37,20,frost(),Face::Medium);
    iconButton({x+w-34,t+37},PanelBack,Icon::Close,L"收起参数  ·  Tab",false,17,31);
    thinRule(x+25,t+69,w-50);
    float y=t+100;
    auto range=[&](int id,std::wstring_view title,const std::wstring& value,float f,Color c,const wchar_t* hint){
        cv.text(title,x+26,y,14.5f,frost(.93f));
        cv.text(value,x+w-26,y,14,c,Face::Mono,Align::Right);
        ruler(x+28,y+23,w-56,f,id,c,hint);
        y+=53;
    };
    auto& d=a.aim;
    range(Distance,L"观测半径",fmt(L"%.1f M",d.camera.x),(d.camera.x-7)/53.f,ice(),L"改变与黑洞的距离。静止相机保持在能层外");
    range(Elev,L"盘面仰角",fmt(L"%+.1f°",deg(d.camera.y)),float(.5+d.camera.y/(178*rad)),ice(),L"拖动画面也可以环绕观察");
    range(Fov,L"垂直视场",fmt(L"%.1f°",deg(2*std::atan(d.lens.x))),
        float((std::log(d.lens.x)-std::log(.044))/std::log(1.35/.044)),ice(),L"按住 Shift 再滚轮调整视场");
    range(Exp,L"曝光补偿",fmt(L"%+.2f EV",d.lens.w),(d.lens.w+4.5f)/6.f,amber(),L"以 2 为底的亮度级差");
    range(Bloom,L"镜头辉光",fmt(L"%.0f %%",d.clock.w*100),d.clock.w,amber(),L"改变高亮区域的光晕");
    range(Clouds,L"盘面薄雾",fmt(L"%.0f %%",d.fx.y*100),d.fx.y,amber(),L"改变薄盘附近气体的风格化体积光");
    range(ColorShift,L"相对论频移强度",fmt(L"%.0f %%",d.flags.y*100),d.flags.y,amber(),L"控制艺术着色时的频移混合。频移图层始终按原始 g 着色");
    const wchar_t* grades[]={L"轻量",L"均衡",L"精细"};
    y+=6;
    button({x+25,y-4,151,36},Quality,std::wstring(L"质量   ")+grades[quality],Icon::Grid,false,L"切换内部渲染分辨率上限和光线积分步长");
    button({x+186,y-4,163,36},FlipTime,d.flags.z>.5f?L"传播延迟  开":L"传播延迟  关",Icon::Clock,d.flags.z>.5f,L"根据光程回看吸积盘发光时刻");
    cv.text(fmt(L"视界  %.3f M      最内稳定圆轨道  %.3f M",gr::horizon(d.camera.w),gr::isco(d.camera.w)),x+25,y+61,13,muted());
    if(b-y>120){
        cv.text(views[a.preset].note,x+25,y+94,13.0f,muted());
        cv.text(L"F3   显示性能读数",x+25,y+122,13,muted(.75f));
    }
}
inline void Desk::showGuide(){
    cv.fill({0,0,width,height},hex(0x020509,.82f));
    expose({0,0,width,height},Close);
    float w=865,h=598,x=width*.5f-w*.5f,y=height*.5f-h*.5f;
    Rect r{x,y,w,h};
    cv.fill(r,hex(0x0D161F,.994f),18);
    cv.edge(r,frost(.24f),1,18);
    expose(r,HelpSurface);
    emblem(cv,{x+52,y+48},15);
    cv.text(L"光锥   /   使用手册",x+88,y+47,22,frost(),Face::Medium);
    iconButton({x+w-44,y+48},Close,Icon::Close,L"关闭",false,17,36);
    const wchar_t* topics[]={L"快速上手",L"光路与计时",L"模型范围",L"光环与时镜",L"拍片与保存",L"数据来源",L"自由落体"};
    for(int i=0;i<7;i++){
        float tx=x+40+i*114;
        Rect box{tx,y+88,112,40};
        expose(box,200+i);
        bool on=helpPage==i;
        cv.label(topics[i],box,15,on?amber():hot(200+i)?frost():muted(),Face::Medium,Align::Left);
        if(on)cv.line({tx,y+133},{tx+83,y+133},amber(),2);
    }
    thinRule(x+40,y+134,w-80);
    float sy=y+(helpPage==0?163:174);
    auto row=[&](const wchar_t* name,const wchar_t* p1,const wchar_t* p2){
        cv.text(name,x+43,sy,15,ice(),Face::Medium);
        cv.text(p1,x+231,sy,15,frost());
        cv.text(p2,x+231,sy+(helpPage==0?19:27),14,muted());
        sy+=helpPage==0?45.f:72.f;
    };
    if(helpPage==0){
        row(L"1    观测",L"拖动鼠标环绕，滚轮推近，按住 Shift 滚动改变视场。",L"右键拖动平移构图。← / → 切换机位。P 自动巡航，R 复位。");
        row(L"2    光路",L"单击观测画面，查看这一束光。按 B 比较临界线两侧。",L"在右图拖动旋转，滚轮缩放，右键平移。在底部时间轴拖动查看过程。");
        row(L"3    回声",L"同一次闪光有几次抵达？拖动左图移光源，点击编号逐条看。",L"改变质量可比较到达时差。换自旋时重新求解。按 E 保存轨迹 CSV。");
        row(L"4    透镜",L"左右拖动分界线，比较同一片天空经过引力透镜前后的形状。",L"把 PNG、JPEG 或 BMP 拖入窗口试试。图像只在本地解码。");
        row(L"5    时镜",L"选中右侧光幕的一点，观察它的两个像。改变质量，看看时差如何变化。",L"可拖入本地 MP4。A、B 是原片的坐标时刻，时差按光程计算，不受循环影响。");
        row(L"6    光环",L"沿着阴影边缘展开一整圈。拖动取样，滚轮调深度，点击自旋看错位。",L"按 ← 或 → 跳一个极向周期，按空格连续放大。深度轴使用对数刻度。");
        row(L"7    坠落",L"越过视界后按 B 回头看，点「听母船信号」听远方传来的声音。",L"按 L 放映《回信》。也可拖入 WAV、MP3 或 M4A，让自己的声音传到视界内。");
        row(L"常用按键",L"空格暂停，T 切换演示速度，M 控制声音，Tab 打开观测参数。",L"H 隐去界面，F11 全屏，F3 显示性能，S 保存高清图，Esc 返回。");
    }else if(helpPage==1){
        row(L"一个像素",L"从静止观测者发出一条过去指向的光线，沿 Kerr 零测地线回溯。",L"它可以多次穿过赤道，再到达 80 M 的天球，或落到视界外的停止面。");
        row(L"临界对射",L"数值定位阴影边界，再从同一方向的内外两侧各偏移一点。",L"两条几乎重合的光线可能分道扬镳。圈数是球面累计转角除以 2π。");
        row(L"一次闪光",L"从距中心 80 M 的静止点光源出发，沿不同光路抵达同一观测点。",L"回声实验的观测半径是 22 M。程序搜索多重像，时间最短的排在前面。");
        row(L"谁的时间",L"回声的时间轴使用坐标时间，抵达时差换算为观测者的固有时。",L"匀速与变速只控制演示节奏。亮点和提示音是为帮助辨认而加的标记。");
        row(L"单位与方向",L"长度 M = GM/c²，时间 M = GM/c³。取太阳质量时约为 4.93 微秒。",L"气体绕轴的方向固定。正自旋与它同向，负自旋与它相反。");
    }else if(helpPage==2){
        row(L"时空",L"采用定常的 Kerr 真空解。前六项实验每帧都使用静止观测者。",L"巡航是相机运镜，没有加入飞船高速运动导致的额外光行差。");
        row(L"画面与测量",L"画面使用 GPU 单精度积分。查询和回声使用 CPU 双精度独立重算。",L"临界线附近极小偏差会不断放大。比像素更近的两个像可能重叠。");
        row(L"亮度与色彩",L"吸积盘是程序化发光薄盘与近盘薄雾，配有频移和传播延迟。",L"颜色经过艺术映射。未模拟磁场、流体演化或真实望远镜的成像响应。");
        row(L"三维示意",L"轨迹按 Boyer–Lindquist 坐标嵌入三维，中心网格球表示外视界。",L"默认用反双曲正弦压缩径向距离。等比模式仍是坐标图，不表示固有距离。");
        row(L"多重像",L"搜索器只显示找到的前四条光路，不保证找到所有极暗的高阶像。",L"回声使用透明环境中的理想脉冲。点的大小和声音不代表物理通量。");
    }else if(helpPage==3){
        row(L"光环的放大指数",L"同一个方位上，选点到临界线的距离除以临界半径，记为相对偏移。",L"指数 6 表示百万分之一，指数 100 表示 10 的负 100 次方。");
        row(L"为什么会重复",L"越接近临界线，光越能在黑洞附近绕行。A 和 B 的极向振荡相差一次。",L"无自旋时，偏移量每缩小约 535 倍，天球图案就重复一次。自旋会引起错位。");
        row(L"能看这么细吗",L"这里展示的是理想几何光学的数学极限，现实中会受到波长等因素限制。",L"右图用近临界展开和周期插值。两点读数用正则化积分另算，保持相对偏移。");
        row(L"时镜的时钟",L"把一段循环影像投到半径 80 M 的静止光幕上。所有位置共享坐标时间。",L"在同一次观测里，每个像素减去自己的传播时间。右侧是选点对应的整帧。");
        row(L"时镜的读数",L"A 和 B 按原片循环显示，时差保留完整光程差，未换算为观测者固有时。",L"质量调到最左端会关闭时差，便于对照。载入 MP4 仅截取前 8 秒画面。");
    }else if(helpPage==4){
        row(L"取景",L"按 V 进入拍片。程序已准备好两个机位，先点「预演」就能看。",L"鼠标左键拖动环绕，右键平移，按 Ctrl 滚动可调整画面倾斜角度。");
        row(L"设置机位",L"选好一个角度，点「设为起点」。再选另一个角度，点「设为终点」。",L"点击缩略图可回到对应机位。可切换过渡方式、时长、分辨率和声音。");
        row(L"导出短片",L"点「导出 MP4」开始。程序在后台逐帧计算，可以继续观测。",L"关闭程序会取消尚未完成的导出。只输出渲染画面和可选的合成配乐。");
        row(L"保存与查找",L"S 保存 PNG。光路和回声模式按 E 导出轨迹。F2 打开上次保存的文件夹。",L"默认保存到程序旁的 captures 文件夹。创建失败时尝试「图片」中的 Lightcone。");
        row(L"时镜逐帧查看",L"拖入 MP4 后，按 ← 或 → 暂停并前后移动一个缓存帧。",L"原片按时间戳重采样到每秒 24 帧。时差连续，画面是在相邻帧间插值的结果。");
    }else if(helpPage==6){
        row(L"出发",L"相机沿从无穷远静止释放的径向轨道下落，从 16 M 开始显示。",L"点「放映回信」或按 L 观赏长镜头。拖入自己的声音后，可按 V 导出影片。");
        row(L"视界",L"越过视界后，外面发来的光仍能追上你。你向外发的光却回不到母船。",L"阴影角半径来自光子球的临界方向。其数值不包含前景气体和镜头光晕。");
        row(L"440 Hz",L"设一艘母船静止在正后方的 80 M 处，把 440 Hz 音调调制到下行光束。",L"反复点右上按钮听接收音、原音或关闭。青点是视线标记。真空中没有声波。");
        row(L"往返时间",L"母船发来一束径向光，你在此刻接收并立刻反射，母船等多久才收到？",L"这个读数用母船自己的时钟。视界上出射光停在视界，视界内则继续向内。");
        row(L"两种速率",L"默认每秒缩小相同比例的半径。按固有时 1 × 则按下落者的时钟播放。",L"读数里的剩余时间指向 r = 0。演示在 0.12 M 暂停，未模拟潮汐损伤。");
    }else{
        row(L"天空",L"NASA / Goddard Space Flight Center Scientific Visualization Studio",L"Deep Star Maps 2020 · galactic coordinates · Hipparcos-2, Tycho-2, Gaia DR2");
        row(L"显示方式",L"从亮星层提取 263,806 个局部亮度峰，弥散银河单独采样。",L"这里把地球附近看到的星空用作远景，未重建某个具体天体周围的环境。");
        row(L"测地线",L"S. E. Gralla & A. Lupsasca, Null Geodesics of the Kerr Exterior (2020)",L"零测地线用 Mino 参数积分。方程、参考文献和验证方法见随附的技术说明。");
        row(L"数值方法",L"GPU 四阶 Runge–Kutta–Nyström，CPU 高阶幂级数递推。",L"反求多重像采用对数径向采样、三角剖分初值和局部牛顿迭代。");
        row(L"程序",L"LIGHTCONE    /    Windows x64    /    Direct3D 11    /    1.0",L"图像、音效和轨迹都在本地生成。程序无需联网，不会上传你的文件。");
    }
    thinRule(x+40,y+h-66,w-80);
    cv.text(L"←    →    切换章节",x+42,y+h-32,13,muted());
    button({x+w-158,y+h-51,116,36},Close,L"回到实验",Icon::Back,true);
}
} // namespace lc
