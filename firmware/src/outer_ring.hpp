#pragma once
#include <stdint.h>
#include <math.h>

namespace cw {
constexpr int outerRadius=215;
constexpr int outerHalfWidth=8;

// The tip moves less than half a pixel per frame at one turn per minute.
// Keep the fractional centre until we blend the edge into the canvas.
template<class Screen> void sweepCap(Screen &g,float cx,float cy,uint16_t ink,bool buffered) {
    const int x=lroundf(cx), y=lroundf(cy);
    if (!buffered) {
        g.fillSmoothCircle(x,y,outerHalfWidth,ink);
        return;
    }
    constexpr int edge=outerHalfWidth+1;
    for (int j=y-edge;j<=y+edge;++j) {
        for (int i=x-edge;i<=x+edge;++i) {
            const float dx=i-cx, dy=j-cy, d2=dx*dx+dy*dy;
            if (d2<=outerHalfWidth*outerHalfWidth) g.drawPixel(i,j,ink);
            else if (d2<edge*edge)
                g.fillRectAlpha(i,j,1,1,uint8_t(255.f*(edge-sqrtf(d2))),ink);
        }
    }
}

// Shared by the running sweep, both buttons and the clipped tip refresh.
// M5GFX counts both edge pixels. Radii 207..223 give a 17 px stroke.
template<class Screen> void paintOuter(Screen &g,float degrees,uint16_t ink,bool buffered) {
    constexpr int outer=outerRadius+outerHalfWidth, inner=outerRadius-outerHalfWidth;
    const int x=g.width()/2, y=g.height()/2;
    g.fillArc(x,y,outer,inner,0,360,g.color565(23,34,48));
    if (degrees<=0) return;
    if (degrees>360) degrees=360;
    g.fillArc(x,y,outer,inner,270,270+degrees,ink);
    if (degrees<360) {
        const float rad=degrees*0.01745329251994329577f;
        g.fillSmoothCircle(x,y-outerRadius,outerHalfWidth,ink);
        sweepCap(g,x+outerRadius*sinf(rad),y-outerRadius*cosf(rad),ink,buffered);
    }
}
} // namespace cw
