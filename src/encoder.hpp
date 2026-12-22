#pragma once
#include "video.hpp"
#include "sound.hpp"
#include <strmif.h>
#include <codecapi.h>

// Portable executable, native Microsoft Media Foundation H.264/AAC encoder.
// Frames are rendered into an off-screen target from two camera poses.
// Both streams use the same integer clock; the wall-clock GPU rate is irrelevant.
namespace lc {
struct Mp4Writer {
    ComPtr<IMFByteStream> file;
    ComPtr<IMFSinkWriter> writer;
    DWORD picture=0,audio=0;
    UINT width=0,height=0;
    bool score=false,created=false;
    fs::path output,partial;
    static constexpr int fps=30;
    static constexpr int samplesPerFrame=SoundField::rate/fps;
    std::vector<BYTE> nv12;
    static LONGLONG stamp(int f){return 10000000LL*f/fps;}
    void setup(const fs::path& destination,UINT w,UINT h,bool music){
        if(!w||!h||(w&1)||(h&1)||w>3840||h>2160)throw std::runtime_error("Invalid encoder dimensions");
        output=destination;partial=destination;partial+=L".part";
        if(fs::exists(output))throw std::runtime_error("Output file exists");
        width=w;height=h;score=music;nv12.resize(w*h*3/2);
        LC_CHECK(MFCreateFile(MF_ACCESSMODE_WRITE,MF_OPENMODE_FAIL_IF_EXIST,MF_FILEFLAGS_NONE,partial.c_str(),&file));
        created=true;
        ComPtr<IMFAttributes> opts;
        LC_CHECK(MFCreateAttributes(&opts,4));
        LC_CHECK(opts->SetGUID(MF_TRANSCODE_CONTAINERTYPE,MFTranscodeContainerType_MPEG4));
        LC_CHECK(opts->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS,FALSE));
        LC_CHECK(MFCreateSinkWriterFromURL(nullptr,file.Get(),opts.Get(),&writer));
        auto videoFormat=[&](const GUID& subtype){
            ComPtr<IMFMediaType> video;
            LC_CHECK(MFCreateMediaType(&video));
            LC_CHECK(video->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Video));
            LC_CHECK(video->SetGUID(MF_MT_SUBTYPE,subtype));
            LC_CHECK(MFSetAttributeSize(video.Get(),MF_MT_FRAME_SIZE,w,h));
            LC_CHECK(MFSetAttributeRatio(video.Get(),MF_MT_PIXEL_ASPECT_RATIO,1,1));
            LC_CHECK(MFSetAttributeRatio(video.Get(),MF_MT_FRAME_RATE,fps,1));
            LC_CHECK(video->SetUINT32(MF_MT_INTERLACE_MODE,MFVideoInterlace_Progressive));
            LC_CHECK(video->SetUINT32(MF_MT_VIDEO_PRIMARIES,MFVideoPrimaries_BT709));
            LC_CHECK(video->SetUINT32(MF_MT_YUV_MATRIX,MFVideoTransferMatrix_BT709));
            LC_CHECK(video->SetUINT32(MF_MT_TRANSFER_FUNCTION,MFVideoTransFunc_709));
            LC_CHECK(video->SetUINT32(MF_MT_VIDEO_NOMINAL_RANGE,MFNominalRange_16_235));
            return video;
        };
        auto h264=videoFormat(MFVideoFormat_H264);
        LC_CHECK(h264->SetUINT32(MF_MT_AVG_BITRATE,h>1080?64000000u:h>720?21500000u:12500000u));
        LC_CHECK(h264->SetUINT32(MF_MT_MPEG2_PROFILE,100)); // High profile
        LC_CHECK(writer->AddStream(h264.Get(),&picture));
        auto input=videoFormat(MFVideoFormat_NV12);
        LC_CHECK(input->SetUINT32(MF_MT_DEFAULT_STRIDE,w));
        LC_CHECK(input->SetUINT32(MF_MT_FIXED_SIZE_SAMPLES,TRUE));
        LC_CHECK(input->SetUINT32(MF_MT_SAMPLE_SIZE,w*h*3/2));
        LC_CHECK(writer->SetInputMediaType(picture,input.Get(),nullptr));
        if(score){
            auto soundType=[](const GUID& type){
                ComPtr<IMFMediaType> mt;LC_CHECK(MFCreateMediaType(&mt));
                LC_CHECK(mt->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Audio));
                LC_CHECK(mt->SetGUID(MF_MT_SUBTYPE,type));
                LC_CHECK(mt->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS,2));
                LC_CHECK(mt->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,SoundField::rate));
                LC_CHECK(mt->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE,16));
                return mt;
            };
            auto aac=soundType(MFAudioFormat_AAC);
            LC_CHECK(aac->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND,24000));
            LC_CHECK(aac->SetUINT32(MF_MT_AAC_PAYLOAD_TYPE,0));
            LC_CHECK(writer->AddStream(aac.Get(),&audio));
            auto pcm=soundType(MFAudioFormat_PCM);
            LC_CHECK(pcm->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT,4));
            LC_CHECK(pcm->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND,SoundField::rate*4));
            LC_CHECK(writer->SetInputMediaType(audio,pcm.Get(),nullptr));
        }
        // B-picture reordering in the Microsoft encoder can move the
        // first video PTS forward one frame relative to the AAC clock.
        // Request display-order encoding when the transform exposes it.
        ComPtr<IMFSinkWriterEx> ex;
        if(SUCCEEDED(writer.As(&ex))){
            for(DWORD index=0;index<12;index++){
                ComPtr<IMFTransform> tr;
                if(FAILED(ex->GetTransformForStream(picture,index,nullptr,&tr)))break;
                ComPtr<ICodecAPI> codec;
                if(SUCCEEDED(tr.As(&codec))){
                    VARIANT value{};value.vt=VT_UI4;value.ulVal=0;
                    codec->SetValue(&CODECAPI_AVEncMPVDefaultBPictureCount,&value);
                }
            }
        }
        LC_CHECK(writer->BeginWriting());
    }
    void write(DWORD track,int frame,const void* data,DWORD count){
        ComPtr<IMFMediaBuffer> storage;ComPtr<IMFSample> sample;
        LC_CHECK(MFCreateMemoryBuffer(count,&storage));
        BYTE* dst=nullptr;LC_CHECK(storage->Lock(&dst,nullptr,nullptr));
        std::memcpy(dst,data,count);LC_CHECK(storage->Unlock());
        LC_CHECK(storage->SetCurrentLength(count));
        LC_CHECK(MFCreateSample(&sample));
        LC_CHECK(sample->AddBuffer(storage.Get()));
        LC_CHECK(sample->SetSampleTime(stamp(frame)));
        LC_CHECK(sample->SetSampleDuration(stamp(frame+1)-stamp(frame)));
        LC_CHECK(writer->WriteSample(track,sample.Get()));
    }
    void send(int frame,const uint32_t* pixels,const short* sound){
        // Limited-range BT.709, 4:2:0. Average each 2x2 footprint in
        // chroma; luma is sampled independently at all four sites.
        BYTE* luma=nv12.data();BYTE* chroma=luma+width*height;
        for(UINT y=0;y<height;y+=2){
            for(UINT x=0;x<width;x+=2){
                int sr=0,sg=0,sb=0;
                auto texel=[&](UINT index){
                    uint32_t v=pixels[index];
                    int r=(v>>16)&255,g=(v>>8)&255,b=v&255;
                    sr+=r;sg+=g;sb+=b;
                    luma[index]=BYTE(16+((2992*r+10064*g+1016*b+8192)>>14));
                };
                UINT start=y*width+x;
                texel(start);texel(start+1);texel(start+width);texel(start+width+1);
                *chroma++=BYTE(128+((-1649*sr-5547*sg+7196*sb+32768)>>16));
                *chroma++=BYTE(128+((7196*sr-6536*sg-660*sb+32768)>>16));
            }
        }
        write(picture,frame,nv12.data(),DWORD(nv12.size()));
        if(score)write(audio,frame,sound,samplesPerFrame*4);
    }
    void finish(){
        LC_CHECK(writer->Finalize());
        writer.Reset();
        file->Close();file.Reset();
        if(!MoveFileW(partial.c_str(),output.c_str()))throw std::runtime_error("Cannot commit completed MP4");
        created=false;
    }
    ~Mp4Writer(){
        writer.Reset();
        if(file){file->Close();file.Reset();}
        if(created)DeleteFileW(partial.c_str()); // Only the unique file created by setup().
    }
};
struct RenderJob {
    std::atomic_bool done=false,cancel=false;
    std::atomic<int> frames=0;
    bool completed=false;
    std::thread task;
    std::string error;
    fs::path path;
    int total=0;
    void render(const CameraCut& cut){
        MediaScope scope;
        Graphics g;g.init();
        Renderer renderer(g);renderer.init();
        RenderSet scene;
        auto surface=g.target(cut.width(),cut.height());
        Mp4Writer writer;
        writer.setup(path,surface.width,surface.height,cut.sound);
        SoundField score;
        std::array<short,2*Mp4Writer::samplesPerFrame> samples{};
        const int count=cut.frames();
        for(int k=0;k<count&&!cancel;++k){
            auto shot=cut.sample(k/double(Mp4Writer::fps));
            // Sample a half-frame shutter as well as distinct subpixels.
            for(int j=0;j<cut.spp();j++){
                double dt=((j+.5)/cut.spp()-.5)*.5;
                auto view=cut.sample(std::max(.0,(k+dt)/Mp4Writer::fps));
                view.clock.y=.093f;
                view.view.z=Renderer::jitter(1+j,2);
                view.view.w=Renderer::jitter(1+j,3);
                renderer.sample(scene,view,cut.width(),cut.height(),float(j)/(j+1));
            }
            renderer.finish(scene,shot,surface);
            auto pixels=g.read<uint32_t>(surface);
            if(cut.sound){
                score.input.spin=shot.camera.w;score.input.elev=shot.camera.y;
                score.input.volume=.91*smooth(0.,.46,k/30.)*smooth(.03,.76,(count-k)/30.);
                if(k==0)score.effect(4);
                if(k==count/2)score.chime(220.,.08,3.8,-.35);
                score.samples(samples.data(),Mp4Writer::samplesPerFrame);
            }
            writer.send(k,pixels.data(),samples.data());
            frames=k+1;
        }
        if(!cancel){writer.finish();completed=true;}
    }
    void story(const fall::Tape& tape){
        MediaScope scope;
        Graphics g;g.init();
        Renderer renderer(g);renderer.init();
        RenderSet scene;
        auto surface=g.target(1920,1080);
        Canvas titles;titles.init();
        Mp4Writer writer;
        writer.setup(path,surface.width,surface.height,true);
        std::array<short,2*Mp4Writer::samplesPerFrame> buffer{};
        for(int i=0;i<total&&!cancel;i++){
            double at=double(i)/Mp4Writer::fps;
            fall::renderMoment(renderer,titles,scene,surface,*tape,at,4,Mp4Writer::fps);
            auto readback=g.read<uint32_t>(surface);
            for(int j=0;j<Mp4Writer::samplesPerFrame;j++){
                auto p=tape->sample(Mp4Writer::samplesPerFrame*i+j);
                double gain=tape->own?.81:.50;
                buffer[2*j]=short(std::lround(gain*p.l));
                buffer[2*j+1]=short(std::lround(gain*p.r));
            }
            writer.send(i,readback.data(),buffer.data());frames=i+1;
        }
        if(!cancel){writer.finish();completed=true;}
    }
    bool active()const{return task.joinable();}
    void startStory(const fall::Tape& tape,const fs::path& to){
        if(active()||!tape)throw std::runtime_error("Cannot begin movie");
        path=to;total=int(tape->total)*Mp4Writer::fps;
        cancel=false;done=false;completed=false;frames=0;error.clear();
        task=std::thread([this,tape](){
            try{story(tape);}
            catch(const std::exception& e){error=e.what();}
            catch(...){error="Letter encoding failure";}
            done=true;
        });
    }
    void start(CameraCut cut,const fs::path& to){
        if(active())throw std::runtime_error("A movie is already rendering");
        path=to;total=cut.frames();
        cancel=false;done=false;completed=false;frames=0;error.clear();
        task=std::thread([this,cut](){
            try{render(cut);}
            catch(const std::exception& e){error=e.what();}
            catch(...){error="Encoding failure";}
            done=true;
        });
    }
    ~RenderJob(){cancel=true;if(active())task.join();}
};
} // namespace lc

