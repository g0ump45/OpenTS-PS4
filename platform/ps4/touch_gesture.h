/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <algorithm>
#include <cstdlib>
struct PS4TouchPoint {int x=0,y=0,id=0;};
struct PS4TouchMotion {int panX=0,panY=0,zoom=0;};
class PS4TouchGesture {
    int count=0,x=0,y=0,id=-1,second=-1,distance=0,remainderX=0,remainderY=0;
public:
    PS4TouchMotion Update(int fingers,PS4TouchPoint const *points,bool enabled){
        PS4TouchMotion out;
        if(!enabled||fingers<1||fingers>2){*this={};return out;}
        if(fingers==1){
            if(count==1&&id==points[0].id){
                remainderX+=std::clamp(x-points[0].x,-256,256);remainderY+=std::clamp(y-points[0].y,-256,256);
                out.panX=remainderX/4;out.panY=remainderY/4;remainderX%=4;remainderY%=4;
            }
            x=points[0].x;y=points[0].y;id=points[0].id;
        }else{
            int d=std::abs(points[0].x-points[1].x)+std::abs(points[0].y-points[1].y);
            bool same=count==2&&((id==points[0].id&&second==points[1].id)||(id==points[1].id&&second==points[0].id));
            if(same&&std::abs(d-distance)>=160){out.zoom=d>distance?1:-1;distance=d;}
            if(!same)distance=d;id=points[0].id;second=points[1].id;
            remainderX=remainderY=0;
        }
        count=fingers;return out;
    }
};
