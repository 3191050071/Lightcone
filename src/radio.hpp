#pragma once
#include "video.hpp"
#include "letter.hpp"
namespace lc {
inline bool isSoundtrack(const fs::path& file){
    auto ext=file.extension().wstring();
    for(auto suffix:{L".wav",L".mp3",L".m4a"})if(!_wcsicmp(ext.c_str(),suffix))return true;
    return false;
}
inline int dropAction(const fs::path& file){return isSoundtrack(file)?RadioFile:isMovie(file)?Movie:Photo;}
inline fs::path chooseSoundtrack(HWND window){
    wchar_t path[32768]{};
    OPENFILENAMEW box{};
    box.lStructSize=sizeof(box);box.hwndOwner=window;
    box.lpstrFilter=L"本地音频  ·  立体声或单声道\0*.wav;*.mp3;*.m4a\0\0";
    box.lpstrFile=path;box.nMaxFile=_countof(path);
    box.lpstrTitle=L"回信   /   把录音的开头最多 30 秒发给下落者";
    box.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|OFN_FILEMUSTEXIST|OFN_EXPLORER;
    return GetOpenFileNameW(&box)?fs::path(path):fs::path{};
}
// Samples, never a filename or network URL, are handed to the sound thread.
inline fall::Recording audioFile(const fs::path& file,std::atomic_bool& stop){
    if(!isSoundtrack(file)||!fs::is_regular_file(file))throw std::runtime_error("Unsupported audio format");
    MediaScope scope;
    ComPtr<IMFByteStream> src;
    LC_CHECK(MFCreateFile(MF_ACCESSMODE_READ,MF_OPENMODE_FAIL_IF_NOT_EXIST,MF_FILEFLAGS_NONE,file.c_str(),&src));
    ComPtr<IMFSourceReader> reader;
    LC_CHECK(MFCreateSourceReaderFromByteStream(src.Get(),nullptr,&reader));
    constexpr DWORD streamId=DWORD(MF_SOURCE_READER_FIRST_AUDIO_STREAM);
    LC_CHECK(reader->SetStreamSelection(DWORD(MF_SOURCE_READER_ALL_STREAMS),FALSE));
    LC_CHECK(reader->SetStreamSelection(streamId,TRUE));
    ComPtr<IMFMediaType> pcm;
    LC_CHECK(MFCreateMediaType(&pcm));
    LC_CHECK(pcm->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Audio));
    LC_CHECK(pcm->SetGUID(MF_MT_SUBTYPE,MFAudioFormat_PCM));
    LC_CHECK(pcm->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE,16));
    if(FAILED(reader->SetCurrentMediaType(streamId,nullptr,pcm.Get()))){
        LC_CHECK(pcm->DeleteItem(MF_MT_AUDIO_BITS_PER_SAMPLE));
        LC_CHECK(reader->SetCurrentMediaType(streamId,nullptr,pcm.Get()));
    }
    fall::Recording out;
    out.name=file.filename().wstring();out.own=true;
    UINT channels=0,bits=0;
    auto format=[&](){
        ComPtr<IMFMediaType> audio;
        LC_CHECK(reader->GetCurrentMediaType(streamId,&audio));
        GUID subtype{};LC_CHECK(audio->GetGUID(MF_MT_SUBTYPE,&subtype));
        UINT hz=0;LC_CHECK(audio->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,&hz));
        LC_CHECK(audio->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS,&channels));
        LC_CHECK(audio->GetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE,&bits));
        if(subtype!=MFAudioFormat_PCM||hz<8000||hz>192000||channels<1||channels>2||
           (bits!=16&&bits!=24&&bits!=32&&bits!=8)||(!out.data.empty()&&int(hz)!=out.rate))
            throw std::runtime_error("Unsupported audio sample type");
        out.rate=int(hz);
    };
    format();
    for(int i=0;i<16000&&out.data.size()<size_t(30*out.rate)&&!stop;i++){
        DWORD flags=0;
        ComPtr<IMFSample> sample;
        LC_CHECK(reader->ReadSample(streamId,0,nullptr,&flags,nullptr,&sample));
        if(flags&MF_SOURCE_READERF_ERROR)throw std::runtime_error("Error reading sound");
        if(flags&MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED)format();
        if(sample){
            ComPtr<IMFMediaBuffer> data;
            LC_CHECK(sample->ConvertToContiguousBuffer(&data));
            DWORD bytes=0;
            LC_CHECK(data->GetCurrentLength(&bytes));
            UINT width=bits/8;
            size_t start=out.data.size();
            size_t count=std::min(size_t(bytes/(channels*width)),size_t(30*out.rate)-start);
            out.data.resize(start+count);
            BYTE* base=nullptr;DWORD real=0;
            LC_CHECK(data->Lock(&base,nullptr,&real));
            if(!base||real<count*width*channels){data->Unlock();throw std::runtime_error("Truncated PCM packet");}
            auto one=[&](const BYTE* ptr){
                if(width==1)return short((int(*ptr)-128)*256);
                short v;std::memcpy(&v,ptr+width-2,2);return v;
            };
            for(size_t k=0;k<count;k++){
                const BYTE* at=base+k*channels*width;
                out.data[start+k]={one(at),one(at+width*(channels-1))};
            }
            LC_CHECK(data->Unlock());
        }
        if(flags&MF_SOURCE_READERF_ENDOFSTREAM)break;
    }
    return out;
}
struct LetterJob {
    std::thread worker;
    std::atomic_bool cancel=false,done=false;
    fall::Tape result,original;
    bool active()const{return worker.joinable();}
    void begin(const fs::path& path){
        if(active())throw std::runtime_error("Audio reader busy");
        cancel=false;done=false;result.reset();
        worker=std::thread([this,path](){
            try{
                auto source=path.empty()?fall::Recording::score():audioFile(path,cancel);
                if(!cancel)result=std::make_shared<fall::Transmission>(source,&cancel);
            }catch(...){result.reset();}
            done=true;
        });
    }
    void poll(Desk& ui){
        if(!active())return;
        if(ui.a.mode!=Mode::Fall)cancel=true;
        if(!done)return;
        worker.join();ui.radioLoading=false;
        if(!cancel){
            if(result){
                if(!result->own)original=result;
                ui.playLetter(result);
            }else ui.message(L"无法读取录音。请用至少 0.25 秒的本地立体声或单声道 WAV、MP3、M4A",4.);
        }
        result.reset();
    }
    ~LetterJob(){cancel=true;if(active())worker.join();}
};
} // namespace lc
