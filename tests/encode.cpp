#include "encoder.hpp"
#include <cstdio>
int wmain(int argc,wchar_t** argv){
    if(argc<2)return 2;
    lc::CameraCut cut;
    cut.begin(lc::lensShot(0),85,1.35);
    cut.quality=argc>2?_wtoi(argv[2]):0;
    if(cut.quality<0||cut.quality>2)return 2;
    cut.length=0;
    if(argc>3)cut.sound=_wtoi(argv[3])!=0;
    lc::RenderJob job;
    double start=lc::now();
    job.start(cut,argv[1]);
    job.task.join();
    printf("Rendered %d of %d frames in %.3fs at %dx%d, audio=%d\n",job.frames.load(),cut.frames(),lc::now()-start,cut.width(),cut.height(),cut.sound);
    if(!job.error.empty()||!job.completed){
        printf("Failure: %s\n",job.error.c_str());return 1;
    }
    printf("ENCODE_OK\n");return 0;
}

