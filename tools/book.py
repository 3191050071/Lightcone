"""Create the Chinese field guide from native screenshots and measured results.
Uses ReportLab, Windows fonts and the assets staged by tools/book.ps1.
No foreign media or font files are packaged with the project sources.
"""
from pathlib import Path
import os,math
from reportlab.pdfgen.canvas import Canvas
from reportlab.lib.colors import HexColor
from reportlab.pdfbase import pdfmetrics as pm
from reportlab.pdfbase.ttfonts import TTFont
from pypdf import PdfReader

os.chdir(Path(__file__).resolve().parents[1])
assets=Path('tmp/pdfs')
dest=Path('output/pdf/Lightcone-Guide.pdf')
fontroot=Path(os.getenv('WINDIR','C:/Windows'))/'Fonts'
faces={'cn':'msyh.ttc','strong':'msyhbd.ttc','thin':'msyhl.ttc','mono':'consola.ttf',
       'sem':'segoeuisl.ttf','bold':'segoeuib.ttf','ink':'segoeui.ttf'}
for alias,f in faces.items():pm.registerFont(TTFont(alias,str(fontroot/f),subfontIndex=0))
W,H=960,600
c=Canvas(str(dest),pagesize=(W,H),pageCompression=1,lang='zh-CN',invariant=0)
c.setTitle('光锥 | 黑洞观测手册')
c.setAuthor('Lightcone')
c.setSubject('七个实时实验与一段从视界内听完的旋律')
c.setCreator('Lightcone / Field Guide')
c.setViewerPreference('DisplayDocTitle','true')
nav=['封面','从这里开始','回信','两个时钟','观测','光路','回声','透镜','时镜','光环','坠落','拍片','数值验证','按键与资料']
night='#070F17';paper='#F4F1E9';chalk='#F6F6EF';deep='#122531';amber='#FACA8F';blue='#8ADBF3'
copper='#994919';teal='#006577';coral='#FF9F84';shade='#4D6470';mist='#B2C3CB'
n=0;warn=[]
def color(x):return HexColor(x)
def box(x,y,w,h,fill,alpha=1):
    c.saveState();c.setFillColor(color(fill));c.setFillAlpha(alpha)
    c.rect(x,H-y-h,w,h,stroke=0,fill=1);c.restoreState()
def line(x,y,a,b,col,weight=.7,opacity=1):
    c.saveState();c.setStrokeColor(color(col));c.setLineWidth(weight);c.setStrokeAlpha(opacity)
    c.line(x,H-y,a,H-b);c.restoreState()
def circle(x,y,r,col,outline=False,thick=1):
    c.setLineWidth(thick);c.setStrokeColor(color(col));c.setFillColor(color(col))
    c.circle(x,H-y,r,stroke=int(outline),fill=int(not outline))
def text(x,y,msg,size=12,face='cn',col=None,align='left',limit=0):
    msg=str(msg)
    col=col or fg
    tw=pm.stringWidth(msg,face,size)
    left=x if align=='left' else x-tw if align=='right' else x-.5*tw
    if left<0 or left+tw>W+.01 or (limit and tw>limit+.01):
        warn.append((n,round(tw,1),limit,msg))
    c.setFillColor(color(col));c.setFont(face,size);c.drawString(left,H-y,msg)
    return tw
def lines(x,y,items,size=12,face='cn',col=None,dy=21,limit=0):
    for i,p in enumerate(items):text(x,y+dy*i,p,size,face,col,limit=limit)
def plot(asset,x,y,w,h=None,ax=.5,ay=.5):
    if h is None:h=w*9/16
    cw=max(w,h*16/9);ch=cw*9/16
    c.saveState()
    path=c.beginPath();path.rect(x,H-y-h,w,h);c.clipPath(path,stroke=0,fill=0)
    c.drawImage(str(assets/(asset+'.jpg')),x-(cw-w)*ax,H-y-h-(ch-h)*(1-ay),cw,ch)
    c.restoreState()
def wash(x,y,w,h,col,start,end,across=True):
    # Multiply a continuous light ramp into the page to keep text legible.
    c.saveState()
    rect=c.beginPath();rect.rect(x,H-y-h,w,h);c.clipPath(rect,stroke=0,fill=0)
    c.setBlendMode('Multiply')
    c.linearGradient(x,H-y,x+(w if across else 0),H-y-(0 if across else h),
                     [(1-start,)*3,(1-end,)*3],extend=True)
    c.restoreState()
def link(x,y,w,h,target):
    r=(x,H-y-h,x+w,H-y)
    if isinstance(target,int):c.linkRect('',f'page{target}',r,relative=0,thickness=0)
    else:c.linkURL(target,r,relative=0,thickness=0)
def emblem(x,y,ratio=1):
    c.saveState();c.translate(x,H-y);c.scale(ratio,ratio);c.rotate(21)
    c.setLineWidth(1.5);c.setStrokeColor(color(fg));c.circle(0,0,9,stroke=1)
    c.setStrokeColor(color(ac));c.ellipse(-16,-4,16,4,stroke=1)
    c.setFillColor(color(ac));c.circle(13,2.4,2.1,stroke=0,fill=1)
    c.restoreState()
def new(dark=True):
    global fg,bg,n,sub,ac,cool
    if n:c.showPage()
    n+=1
    fg,bg,sub,ac,cool=(chalk,night,mist,amber,blue) if dark else (deep,paper,shade,copper,teal)
    c.bookmarkPage(f'page{n}',fit='Fit')
    c.addOutlineEntry(nav[n-1],f'page{n}',level=0,closed=False)
    box(0,0,W,H,bg)
def top(section):
    emblem(57,33,.82)
    text(80,37,'光 锥',11.3,'strong');text(128,37,'L I G H T C O N E',9.7,'bold',sub)
    text(915,37,section,10.6,'mono',ac,'right')
    line(45,54,915,54,sub,.6,.35)
    link(42,17,215,33,2)
def bottom(label):
    line(45,555,915,555,sub,.6,.36)
    text(45,578,'返回目录',10,'strong',ac);link(43,560,65,30,2)
    text(126,578,label,10,'cn',sub)
    text(915,578,f'{n:02d}    /    {len(nav):02d}',10.8,'mono',fg,'right')
def head(title,detail):
    text(45,105,title,31,'strong',limit=853)
    text(46,133,detail,13,'cn',sub,limit=870)
def step(x,y,num,title,detail,width=249):
    text(x,y,num,11.5,'mono',ac)
    text(x+32,y,title,14,'strong',fg,limit=width-31)
    lines(x+32,y+25,detail,11.8,'cn',sub,19.5,width-31)
def field(x,y,title,value,accent=None):
    text(x,y,title,11.4,'cn',sub)
    text(x,y+33,value,27,'sem',accent or fg)
def experiment(key,section,title,detail,asset,steps,note,label,dark):
    new(dark);top(key+'    /    '+section);head(title,detail)
    plot(asset,45,163,588,330.75)
    line(45,507,633,507,sub,.5,.45)
    text(45,528,note,10.8,'cn',sub,limit=590)
    for i,(name,body) in enumerate(steps):step(665,185+116*i,f'0{i+1}',name,body)
    bottom(label)

new()
plot('01_Periastron',0,0,W,H,.82)
wash(0,0,476,H,night,1,0)
wash(0,356,W,244,night,0,.96,False)
emblem(64,54,1.12)
text(94,59,'L I G H T C O N E',12,'bold',chalk)
text(904,60,'FIELD GUIDE     /     01',10,'mono',chalk,'right')
text(52,250,'光 锥',81,'thin',chalk)
text(58,307,'黑洞观测手册',25,'cn',chalk)
line(58,341,131,341,amber,1.6)
lines(58,380,['发出一次闪光，等它沿四条路抵达。','带着一段旋律，越过事件视界。'],14,'cn',chalk,25)
text(58,550,'开始观测    >',13,'strong',amber)
link(44,505,155,73,2)
text(904,550,'七个实验   /   两部短片   /   Windows x64',11.5,'cn',chalk,'right')

new(False)
plot('08_Crescent',0,0,330,600,.55,.5);wash(0,0,330,H,night,.28,.83,False)
text(199,60,'START HERE',10.4,'mono',amber,'right')
text(34,338,'先戴上耳机',27,'strong',chalk)
lines(35,382,['打开 Lightcone.exe，按 L。','这段长镜头放映时，随时可以','拖动画面，自己决定何时回头。'],13.8,'cn',chalk,24,272)
line(35,481,286,481,amber,1)
text(35,515,'按 Esc 返回，数字 1 到 7 切换实验。',12,'cn',chalk,limit=277)
text(35,551,'目录每一行都能点击',11,'cn',amber)
text(377,65,'选择一条光路',29,'strong')
text(914,63,'02   /   14',10,'mono',sub,'right')
rows=[
 ('L','回信','把自己的声音发向黑洞',3),('01','观测','靠近发光盘，读出光的频移',5),
 ('02','光路','让两束光在临界线两侧分开',6),('03','回声','看看一次闪光沿哪些路回来',7),
 ('04','透镜','将照片放到黑洞背后',8),('05','时镜','在同一帧里看见两个时刻',9),
 ('06','光环','沿阴影边缘展开银河的重复像',10),('07','坠落','越过视界，试着发回信号',11),
 ('V','拍片','从两个机位制作一段影片',12),('QA','验证','读懂画面的误差与适用范围',13),
 ('?','速查','按键、数据和资料来源',14)]
for i,(hotkey,name,desc,p) in enumerate(rows):
    y=110+i*41
    line(377,y-22,915,y-22,shade,.5,.4)
    text(380,y+3,hotkey,12,'mono',copper);text(434,y+3,name,13.4,'strong')
    text(526,y+3,desc,12.3,'cn',shade)
    text(913,y+3,f'{p:02d}  >',11.4,'mono',teal,'right')
    link(371,y-20,546,39,p)
line(377,541,915,541,shade,.5,.4)
text(377,573,'如果只看两部短片，建议从 45 秒的《回信》开始，再看《光锥》。',11.2,'cn',shade)

new()
top('L    /    RETURN SIGNAL')
head('二十四秒的旋律，要听多久？','母船静止在半径 80 M 处。你朝黑洞下落，它用光把旋律传给你。')
plot('view0382',45,163,568)
step(644,185,'01','先完整听一遍',['按 L 开始放映。蓝点指向母船。','比较画面两端的时钟读数。'],264)
step(644,281,'02','回到最后三个音',['片尾点「从视界前 2 秒开始」。','波形按母船的时钟排列。','片尾曲线使用你自己的时间。'],264)
step(644,390,'03','换成你自己的声音',['把录音拖进窗口，或按 O 选择文件。','可用 WAV、MP3、M4A。','程序保留开头至多 30 秒。'],264)
text(45,510,'影片第 36.648 秒左右越过视界。届时还有 2.713 秒原曲尚未收到。',11.5,'cn',mist)
text(45,532,'拖动鼠标环视，滚轮变焦，按 B 回到预设运镜。按空格暂停。',11.5,'cn',mist)
bottom('按 V 可以把同一段下落连同收到的声音导出成 1080p 短片。')

new(False)
top('L    /    TWO CLOCKS')
head('为什么最后一个音还在往下滑？','以 440 Hz 的恒定音调为例。相邻两个波峰从母船发出时等间隔，到你这里时相隔越来越远。')
field(46,175,'母船播放','24.000 s',copper)
field(305,175,'下落者听到','42.469 s',teal)
field(592,175,'在视界内听到','6.471 s',copper)
line(46,231,914,231,shade,.7,.46)
text(46,263,'收到的频率  /  Hz',12.4,'strong')
t_end=42.468916786
t_cross=35.998115039
unit=1.3271244e26/(299792458**3)
def frequency(t):
    q=(t_end-t)/unit+2/3*.12*math.sqrt(.06)
    r=(4.5*q*q)**(1/3)
    return 440*math.sqrt(.975)/(1+math.sqrt(2/r))
X=lambda t:87+t/t_end*479
Y=lambda f:481-(f-60)*.78
box(X(t_cross),276,566-X(t_cross),205,copper,.075)
for hz in (100,150,200,250,300):
    y=Y(hz);text(72,y+3,str(hz),10,'mono',shade,'right');line(86,y,566,y,shade,.6,.31)
for t in (0,10,20,30,40):text(X(t),504,str(t),10,'mono',shade,'center')
line(X(t_cross),277,X(t_cross),482,copper,.85)
text(X(t_cross)+6,285,'视界',10,'strong',copper)
for a,b,col in ((0,t_cross,teal),(t_cross,t_end,copper)):
    trace=c.beginPath()
    for j in range(300):
        v=a+(b-a)*j/299
        (trace.moveTo if j==0 else trace.lineTo)(X(v),H-Y(frequency(v)))
    c.setStrokeColor(color(col));c.setLineWidth(2.05);c.drawPath(trace,stroke=1,fill=0)
circle(X(t_cross),Y(frequency(t_cross)),3.6,copper)
line(X(t_cross)-2,Y(frequency(t_cross))+2,X(t_cross)-21,Y(frequency(t_cross))+25,copper,.85)
text(X(t_cross)-24,Y(frequency(t_cross))+32,'217.23',10.7,'mono',copper,'right')
text(326,529,'下落者时间  /  秒',10.8,'cn',shade,'center')
lines(614,279,['在这条轨道上，首音抵达时，','下落者距中心约 6.95 M。末音抵达时，','半径已经降到 0.12 M。'],12.4,'cn',deep,21,289)
lines(614,368,['原曲的最后 2.713 秒，听起来长达','6.471 秒。音高和节奏的变化都由','同一条时间映射决定。'],12.4,'cn',deep,21,289)
lines(614,457,['换入新录音，程序仍把末音对齐终点，','再反求首音到达时的半径。因此不同','时长的录音，拉长倍数也不同。'],12.4,'cn',deep,21,289)
bottom('曲线按母船半径与下落轨道计算。原曲通过光信号调制传递，真空中没有传播声波。')


experiment('01','OBSERVATION','在盘面上找一束蓝移的光',
  '按 1 进入观测。先沿赤道看，再抬高视线。发光盘背面的光会从阴影上下两侧到达眼前。',
  'obs',[
   ('取景',['左键拖动环绕，右键平移。','滚轮改变距离，Shift 加滚轮变焦。','按左右方向键换机位。']),
   ('读出频率比',['按两次 D 切到频移图。移动鼠标，','读第一处稳定盘面交点的频率比。','大于 1 表示蓝移，小于 1 表示红移。']),
   ('翻转自旋',['把自旋从正值推到负值。','气体绕转方向保持不变，观察盘的','内缘、阴影和亮暗分布怎样变化。'])],
   '按 Tab 打开参数，尝试开关传播延迟、调节曝光与画面质量。',
   '气体的轨道频移有物理依据。纹理、光晕和亮度采用艺术映射。',True)

experiment('02','LIGHT PATHS','只差一百亿分之一',
  '在观测画面上点一下，找出这个像素的光从哪里来。按 2 则直接进入临界对射。',
  'pair',[
   ('选一束光',['在左图拖动，右图随之重算。','拖动右图可以旋转轨迹。','滚轮缩放，右键平移。']),
   ('让两条路分开',['按 B 切换单光线与临界对射。','把相对偏移调到十的负十次方，','然后按回车，从头观察分岔。']),
   ('带走数据',['按 E 保存 CSV。每一行有位置、','坐标时间和累计转角。用 ray 列','分组，能得到两条完整采样轨迹。'])],
   '偏移分别施加在临界斜率的内外两侧。两束光之间相隔两倍偏移。',
   '右图可切换径向压缩与等比坐标。图上的直线长度不能当作固有距离。',False)

new()
top('03    /    ECHOES')
head('一次闪光，四次抵达','按 3 进入回声。默认质量为十万太阳质量，自旋为 +0.72。回车重新发光，听每个像抵达时的提示音。')
plot('echo',45,160,496)
step(578,182,'01','改变发光的位置',['拖动左侧画面，移动黑洞背后的光源。','松开时重新发光。右侧轨迹和抵达时差一起更新。'],337)
step(578,275,'02','找到最后抵达的光',['点击左下角的第 4 个编号，转动右侧轨迹。','它在靠近黑洞的地方绕了很远。再点一次恢复。'],337)
step(578,368,'03','把质量提高四十倍',['切到四百万太阳质量。各个像的位置保留，','时差则按质量同比例拉长。'],337)
text(45,469,'相对第一次抵达的时间',11.5,'cn',mist)
delay=[0,1.4581299546,14.025900587,21.029638838]
dx=lambda a:63+814*a/21.029638838
line(63,503,877,503,mist,.84,.79)
for i,(t,col) in enumerate(zip(delay,[amber,blue,coral,'#C6B4FF'])):
    x=dx(t)
    circle(x,503,4,col);line(x,493,x,513,col,.9)
    text(x,488 if i==1 else 531,f'{t:.3f} s',11.2,'mono',col,'center')
text(914,469,'观测者固有时    /    s',10.4,'cn',mist,'right')
bottom('列出反解找到的前四个像。更暗的高阶像仍可能存在，提示音和标记不代表通量。')

experiment('04','GRAVITATIONAL LENS','把你的照片放到黑洞背后',
  '按 4。拖过中间的分界线，看看同一条直线能被折出多少个像。',
  'lens',[
   ('先试经纬网',['拖动分界线，左侧显示直接视线，','右侧显示发生偏折的光。靠近黑洞','时，同一条线会多次出现。']),
   ('放进本地图片',['把有明显轮廓的照片或字样拖进','窗口，也可按 O。程序支持 PNG、','JPEG 和 BMP。']),
   ('看方向如何翻转',['左键拖动旋转图片，右键拖动','调整仰角，滚轮改变图像大小。','按 R 回到初始构图。'])],
   '经纬网和图片提供空间参照。星空取自 NASA 发布的银河与亮星图层。',
   '载入和渲染都在本地完成。自旋滑杆可以连续改变旋转方向。',False)

experiment('05','RETARDED TIME','在同一帧里，看见两个过去',
  '按 5，或直接把随附的 Trefoil.mp4 拖入程序。先暂停，再在右上原片中点一处容易辨认的细节。',
  'Studio-Knot-video',[
   ('找到同一个点',['左侧标记 A 和 B 对应同一个发光','位置。右侧两张小图还原它们各自','出发时的整帧。']),
   ('固定现在，推远过去',['按空格暂停，慢慢向右推质量。','A 的时刻保持不变，B 的时刻','会沿着原片倒退，必要时循环。']),
   ('做一次对照',['把质量调到最左端。空间的弯曲','仍然保留，两个取样时刻重合。','再用左右键逐帧查看。'])],
   '本地影片只取开头至多 8 秒的画面。每秒缓存 24 帧，帧间插值。',
   'A、B 使用光幕的坐标时间，回声页的秒数使用观测者自己的时钟。',True)

new()
top('06    /    PHOTON RING')
head('沿着阴影边缘，展开一整圈','按 6。横向是绕阴影一周的方位角，纵向越往下，离临界线就越近。')
plot('04_Recurrence',45,157,432,315)
plot('ring3',499,157,416,234)
lines(500,418,['无自旋时，偏移每缩小约 535.49 倍，天球图案会近似重现。','连续点三次自旋按钮，切到 +0.96。观察每一层的错位，','再用左右键跳过一个极向振荡周期。'],11.8,'cn',mist,21,414)
text(45,501,'图中每一层，都来自同一片银河。',14,'strong')
text(45,528,'按空格自动推进。拖动选点，滚轮改变深度，按住 Shift 滚动改变纵向显示范围。',11.4,'cn',mist)
bottom('相对偏移可到 10 的负 100 次方。这里研究数学极限，实际望远镜无法分辨这么细的角度。')

new(False)
top('07    /    FREE FALL')
head('回头看，外界还在','按 7 后点「停在视界」。试着同时打开「双半球」和「听母船信号」。')
plot('horizon',45,158,425)
plot('double',488,158,427)
text(45,421,'视界上，朝向中心',13.8,'strong')
text(488,421,'视界内，同时看向相反的两边',13.8,'strong')
lines(45,448,['阴影的角半径约为 42.10 度。松开暂停继续下落，','或拖动底部的半径刻度，比较想看的时刻。','按 B 转身，按 D 隐藏吸积盘。'],12,'cn',shade,21,421)
lines(488,448,['刚过视界，母船发来的信号还在继续。此刻你发出的光','已经回不到母船。点右上按钮，对比接收音和 440 Hz','原音。切换到固有时 1 倍速，可跟着自己的手表下落。'],12,'cn',shade,21,423)
bottom('无自旋、径向下落、从无穷远静止释放。相机在 0.12 M 暂停，未模拟潮汐损伤。')

experiment('V','FILM STUDIO','拍一段自己的镜头',
  '按 V 进入拍片。程序已经准备好两个机位，直接点「预演」就能看到效果。',
  'studio',[
   ('给镜头一个起点',['环绕、平移或变焦。按住 Ctrl','滚动调整倾斜，点「设为起点」。','缩略图可以让你随时回看。']),
   ('再选一个终点',['按左右键换个机位，点「设为终点」。','选择匀速、缓入缓出或往返。','可选时长 4、8、12、20 秒。']),
   ('导出影片',['可选 720p、1080p 或 4K，每秒','30 帧。导出时可以继续观察。','保持程序开启，直到提示完成。'])],
   '观测短片只输出渲染画面和可选的合成配乐。不会采集桌面或麦克风。',
   '在《回信》里按 V 会导出另一类影片，按预设运镜保存收到的声音和计时画面。',True)


new(False)
top('QA    /    NUMERICAL CHECKS')
head('一条光线，算两遍','显卡负责画面，另一套双精度程序重算方向。下图比较四个机位的追迹结果，只统计两次都到达光源球的光线。')
text(46,180,'Kerr 实时追迹与 CPU 参考值的夹角',14,'strong')
text(915,180,'单次步长参数 0.140    /    角度以弧度计',10.8,'cn',shade,'right')
xs=lambda x:185+(math.log10(x)+6)*134
for power in range(-6,0):
    x=xs(10**power)
    line(x,202,x,329,shade,.55,.3)
    text(x,347,'1e'+str(power),10,'mono',shade,'center')
for i,(name,v,col) in enumerate([('中位数',3.64e-6,teal),('第 99 百分位',1.26e-5,teal),('最大值',.01088,copper)]):
    y=222+44*i
    text(47,y+4,name,11.5,'cn',deep)
    line(xs(.000001),y,xs(v),y,col,2.8)
    circle(xs(v),y,4,col)
    text(xs(v)+11,y+4,'%.3g'%v if i!=2 else '.01088',12,'mono',col)
text(46,378,'这 107,324 条光线都到达了光源球。靠近临界线，初始方向的微小误差会被放大。横轴是对数刻度。',11.7,'cn',shade)
line(46,400,915,400,shade,.75,.35)
for i,(value,caption,detail) in enumerate([
    ('487,424','次显卡与 CPU 对照',['同一批方向测四种步长。','样本中逃逸与捕获的判断一致。']),
    ('5,760','条自由落体光线',['另用仿射参数解正则方程，','检查是否还能看见外面的天空。']),
    ('72','条高精度赤道光线',['用 180 位工作精度求转向根，','检验极小偏移下的光环读数。'])]):
    x=46+i*298
    text(x,443,value,26,'sem',teal)
    text(x,468,caption,12.5,'strong',deep)
    lines(x,496,detail,11.5,'cn',shade,18,260)
bottom('以上是指定样本的数值误差。它们不检验吸积盘的光度、色彩和真实天体的符合程度。')

new()
top('INDEX    /    CONTROLS & SOURCES')
head('操作速查','鼠标悬停在控件上可看说明。按 F1 或问号键打开程序里的使用手册。')
entries=[('1 - 7','切换实验'),('Esc','退出放映、收起面板或返回观测'),('F / F11','切换全屏'),('Space','暂停或继续'),('H / P','隐去界面或启动自动巡航'),('L / M','放映回信或控制声音'),('S / E','保存 PNG 或导出光路 CSV'),('V / F2','制作影片或打开输出目录'),('R / Shift + R','复位当前工具或回到初始机位'),('F3','显示当前帧率与内部追迹尺寸')]
for i,(k,v) in enumerate(entries):
    y=176+i*35.4
    line(46,y-17,450,y-17,sub,.5,.29)
    text(47,y+4,k,11.7,'mono',blue)
    text(171,y+4,v,11.2,'cn',chalk,limit=273)
text(496,175,'文件保存在本机',15,'strong')
lines(496,201,['默认位置是程序旁的 captures 文件夹。创建目录失败时，','尝试保存到「图片」里的 Lightcone 文件夹。','影片和录音的读写依赖 Windows 本地媒体组件。'],11.6,'cn',mist,20,408)
text(496,287,'画面怎样生成',15,'strong')
lines(496,312,['星空取自 NASA 发布的 Deep Star Maps 2020。','鸣谢 NASA/Goddard Space Flight Center Scientific','Visualization Studio。发光气体、镜头光晕和声音经过','艺术设计。光路、时差和频率来自理想化时空模型。'],11.6,'cn',mist,20,413)
refs=[
('NASA   /   Deep Star Maps 2020','https://science.nasa.gov/svs/deep-star-maps-2020/'),
('Gralla & Lupsasca   /   Kerr 光线与成像','https://arxiv.org/abs/1910.12873'),
('Chang & Zhu   /   自由落体观测者看到的阴影','https://arxiv.org/abs/1911.02190'),
('Hamilton & Lisle   /   穿越视界的坐标','https://arxiv.org/abs/gr-qc/0411060')]
for j,(label,url) in enumerate(refs):
    y=414+29*j
    text(496,y,label,11.3,'cn',amber)
    text(914,y,'>',11,'mono',amber,'right')
    link(496,y-18,419,26,url)
bottom('详见随附的数值验证、原理与资料来源。程序和两部影片均为本项目独立制作。')
c.save()
pdf=PdfReader(str(dest))
assert len(pdf.pages)==len(nav)
for i,page in enumerate(pdf.pages):
    raw=page.extract_text()
    assert ('光 锥' in raw or '选择一条光路' in raw) and '\ufffd' not in raw
    assert len(raw)>36
links=sum(len(page.get('/Annots',[])) for page in pdf.pages)
assert links>=35 and len(pdf.outline)==14
print('BOOK',len(pdf.pages),'pages',links,'links',dest.stat().st_size,'bytes')
for item in warn:print('WIDTH',item)
if warn:raise SystemExit(1)

