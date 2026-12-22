#pragma once
#include "gpu.hpp"
#include <d2d1.h>
#include <d2d1helper.h>
#include <dwrite.h>
#include <map>
#include <tuple>
#include <string_view>
#include <cstdarg>
#pragma comment(lib,"d2d1.lib")
#pragma comment(lib,"dwrite.lib")
namespace lc {
using Color=D2D1_COLOR_F;
inline Color hex(UINT32 h,float a=1.f){return D2D1::ColorF(h,a);}
inline Color alpha(Color c,float a){c.a*=a;return c;}
inline D2D1_RECT_F box(Rect b){return D2D1::RectF(b.x,b.y,b.r(),b.b());}
inline D2D1_POINT_2F pt(V2 p){return D2D1::Point2F(float(p.x),float(p.y));}
inline std::wstring fmt(const wchar_t* pattern,...){
    wchar_t text[1024]{};
    va_list args;va_start(args,pattern);
    _vsnwprintf_s(text,_countof(text),_TRUNCATE,pattern,args);
    va_end(args);return text;
}
inline std::string utf8(const std::wstring& s){
    if(s.empty())return {};
    int n=WideCharToMultiByte(CP_UTF8,0,s.c_str(),int(s.size()),nullptr,0,nullptr,nullptr);
    std::string out(n,' ');
    WideCharToMultiByte(CP_UTF8,0,s.c_str(),int(s.size()),out.data(),n,nullptr,nullptr);return out;
}
enum class Face { UI,Medium,Bold,Mono,Digits,Light,Title,Serif };
enum class Align { Left,Center,Right };
struct Canvas {
    ComPtr<ID2D1Factory> factory;
    ComPtr<IDWriteFactory> dw;
    ComPtr<ID2D1RenderTarget> rt;
    std::array<ComPtr<ID2D1Bitmap>,2> thumbnails;
    ComPtr<ID2D1SolidColorBrush> pen;
    ComPtr<ID2D1StrokeStyle> rounded;
    ComPtr<ID2D1GradientStopCollection> fading;
    ComPtr<ID2D1RadialGradientBrush> glowBrush;
    struct FontEntry {
        ComPtr<IDWriteTextFormat> font;
    };
    std::map<std::tuple<Face,int,Align>,FontEntry> fonts;
    ID3D11Texture2D* texture=nullptr;
    float width=0,height=0,scale=1,opacity=1;
    void init(){
        LC_CHECK(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,factory.GetAddressOf()));
        LC_CHECK(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),reinterpret_cast<IUnknown**>(dw.GetAddressOf())));
        LC_CHECK(factory->CreateStrokeStyle(D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND,D2D1_CAP_STYLE_ROUND,D2D1_CAP_STYLE_ROUND,
            D2D1_LINE_JOIN_ROUND),nullptr,0,&rounded));
    }
    void detach(){
        pen.Reset();glowBrush.Reset();fading.Reset();rt.Reset();texture=nullptr;
        for(auto& p:thumbnails)p.Reset();
    }
    void attach(const Target& t){
        if(texture==t.tex.Get())return;
        detach();
        ComPtr<IDXGISurface> dx;
        LC_CHECK(t.tex.As(&dx));
        auto props=D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT,
            D2D1::PixelFormat(bgra8,D2D1_ALPHA_MODE_IGNORE),96,96);
        LC_CHECK(factory->CreateDxgiSurfaceRenderTarget(dx.Get(),&props,&rt));
        LC_CHECK(rt->CreateSolidColorBrush(hex(0xffffff),&pen));
        rt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
        texture=t.tex.Get();
    }
    void start(const Target& t,float sc=1.f){
        attach(t);scale=sc;width=float(t.width)/sc;height=float(t.height)/sc;opacity=1;
        rt->BeginDraw();
        rt->SetTransform(D2D1::Matrix3x2F::Scale(sc,sc));
    }
    void end(){LC_CHECK(rt->EndDraw());}
    void clip(Rect q){rt->PushAxisAlignedClip(box(q),D2D1_ANTIALIAS_MODE_ALIASED);}
    void pop(){rt->PopAxisAlignedClip();}
    ID2D1SolidColorBrush* tint(Color c){
        pen->SetColor(alpha(c,opacity));return pen.Get();
    }
    IDWriteTextFormat* font(Face face,float size,Align align) {
        int code=int(std::round(size*8));
        auto& item=fonts[{face,code,align}];
        if(item.font)return item.font.Get();
        const wchar_t* family=L"Microsoft YaHei UI";
        DWRITE_FONT_WEIGHT weight=DWRITE_FONT_WEIGHT_NORMAL;
        if(face==Face::Light)weight=DWRITE_FONT_WEIGHT_LIGHT;
        if(face==Face::Medium)weight=DWRITE_FONT_WEIGHT_SEMI_BOLD;
        if(face==Face::Bold)weight=DWRITE_FONT_WEIGHT_BOLD;
        if(face==Face::Mono)family=L"Cascadia Mono";
        if(face==Face::Digits)family=L"Bahnschrift";
        if(face==Face::Title){family=L"Bahnschrift";weight=DWRITE_FONT_WEIGHT_SEMI_BOLD;}
        if(face==Face::Serif)family=L"Georgia";
        LC_CHECK(dw->CreateTextFormat(family,nullptr,weight,DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,
            float(code)/8.f,L"zh-cn",&item.font));
        item.font->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        item.font->SetTextAlignment(align==Align::Center?DWRITE_TEXT_ALIGNMENT_CENTER:align==Align::Right?DWRITE_TEXT_ALIGNMENT_TRAILING:DWRITE_TEXT_ALIGNMENT_LEADING);
        item.font->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        return item.font.Get();
    }
    float measure(std::wstring_view text,float size,Face face=Face::UI){
        ComPtr<IDWriteTextLayout> lt;
        LC_CHECK(dw->CreateTextLayout(text.data(),UINT32(text.size()),font(face,size,Align::Left),8192,300,&lt));
        DWRITE_TEXT_METRICS tm{};
        lt->GetMetrics(&tm);return tm.widthIncludingTrailingWhitespace;
    }
    void label(std::wstring_view text,Rect b,float size,Color c,Face face=Face::UI,Align align=Align::Left){
        if(text.empty()||c.a*opacity<=.001f)return;
        rt->DrawText(text.data(),UINT32(text.length()),font(face,size,align),box(b),tint(c),
            D2D1_DRAW_TEXT_OPTIONS_NO_SNAP,DWRITE_MEASURING_MODE_NATURAL);
    }
    void thumbnail(int slot,const std::vector<uint32_t>& bgra,Rect where){
        if(bgra.size()!=320*180)return;
        auto& bm=thumbnails[slot];
        if(!bm){
            auto desc=D2D1::BitmapProperties(D2D1::PixelFormat(bgra8,D2D1_ALPHA_MODE_IGNORE),96,96);
            LC_CHECK(rt->CreateBitmap(D2D1::SizeU(320,180),bgra.data(),320*4,&desc,&bm));
        }
        rt->DrawBitmap(bm.Get(),box(where),opacity,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
    }
    void text(std::wstring_view s,double x,double y,float size,Color c,Face face=Face::UI,Align align=Align::Left){
        float w=std::max(1700.f,width*1.4f);
        label(s,{float(x)-(align==Align::Center?w*.5f:align==Align::Right?w:0.f),float(y)-size,w,2*size},size,c,face,align);
    }
    void fill(Rect b,Color col,float radius=0){
        auto br=tint(col);
        if(radius>0)rt->FillRoundedRectangle(D2D1::RoundedRect(box(b),radius,radius),br);
        else rt->FillRectangle(box(b),br);
    }
    void edge(Rect b,Color col,float line=1,float radius=0){
        auto br=tint(col);
        if(radius>0)rt->DrawRoundedRectangle(D2D1::RoundedRect(box(b),radius,radius),br,line);
        else rt->DrawRectangle(box(b),br,line);
    }
    void line(V2 a,V2 b,Color c,float weight=1.f){
        rt->DrawLine(pt(a),pt(b),tint(c),weight,rounded.Get());
    }
    void dot(V2 p,double r,Color c){
        rt->FillEllipse(D2D1::Ellipse(pt(p),float(r),float(r)),tint(c));
    }
    void ring(V2 p,double r,Color c,float w=1.f){
        rt->DrawEllipse(D2D1::Ellipse(pt(p),float(r),float(r)),tint(c),w);
    }
    void path(const std::vector<V2>& pts,Color c,float weight=1,bool fill=false){
        if(pts.size()<2)return;
        ComPtr<ID2D1PathGeometry> pg;
        ComPtr<ID2D1GeometrySink> sink;
        LC_CHECK(factory->CreatePathGeometry(&pg));
        LC_CHECK(pg->Open(&sink));
        sink->BeginFigure(pt(pts.front()),fill?D2D1_FIGURE_BEGIN_FILLED:D2D1_FIGURE_BEGIN_HOLLOW);
        for(size_t i=1;i<pts.size();i++)sink->AddLine(pt(pts[i]));
        sink->EndFigure(fill?D2D1_FIGURE_END_CLOSED:D2D1_FIGURE_END_OPEN);
        LC_CHECK(sink->Close());
        if(fill)rt->FillGeometry(pg.Get(),tint(c));
        else rt->DrawGeometry(pg.Get(),tint(c),weight,rounded.Get());
    }
    void gradient(Rect b,Color a,Color z,bool horizontal=false,float radius=0){
        if(b.w<=0||b.h<=0)return;
        D2D1_GRADIENT_STOP stops[2]={{0,alpha(a,opacity)},{1,alpha(z,opacity)}};
        ComPtr<ID2D1GradientStopCollection> coll;
        LC_CHECK(rt->CreateGradientStopCollection(stops,2,&coll));
        ComPtr<ID2D1LinearGradientBrush> grad;
        auto startPoint=D2D1::Point2F(b.x,b.y),endPoint=D2D1::Point2F(horizontal?b.r():b.x,horizontal?b.y:b.b());
        LC_CHECK(rt->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties(startPoint,endPoint),coll.Get(),&grad));
        if(radius>0)rt->FillRoundedRectangle(D2D1::RoundedRect(box(b),radius,radius),grad.Get());
        else rt->FillRectangle(box(b),grad.Get());
    }
    void glow(V2 p,double r,Color c,float fy=1){
        if(c.a<=0||r<=0)return;
        D2D1_GRADIENT_STOP stops[5]={{0,alpha(c,opacity)},{.146f,alpha(c,.70f*opacity)},{.4f,alpha(c,.26f*opacity)},{.78f,alpha(c,.035f*opacity)},{1,alpha(c,0)}};
        ComPtr<ID2D1GradientStopCollection> coll;
        LC_CHECK(rt->CreateGradientStopCollection(stops,5,&coll));
        ComPtr<ID2D1RadialGradientBrush> grad;
        auto props=D2D1::RadialGradientBrushProperties(pt(p),D2D1::Point2F(),float(r),float(r)*fy);
        LC_CHECK(rt->CreateRadialGradientBrush(props,coll.Get(),&grad));
        rt->FillEllipse(D2D1::Ellipse(pt(p),float(r),float(r)*fy),grad.Get());
    }
};
} // namespace lc

