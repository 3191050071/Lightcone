#include "ring.hpp"
#include <cstdio>
int main(){
    printf("spin,side,p,x,y,t,mino\n");
    for(double a:{0.,.46,.72,-.72,.96,-.96})for(double d:{1.,-1.})for(double log10:{6.,12.,24.,50.,77.,100.}){
        lc::ring::Critical c({22,0.,0.,a},d==1?0.:lc::pi);
        auto r=lc::ring::solve(c,log10);
        printf("%.2f,%d,%d,%.17g,%.17g,%.17g,%.17g\n",a,int(d),int(log10),r.sky.x,r.sky.y,r.time,r.mino);
    }
    return 0;
}
