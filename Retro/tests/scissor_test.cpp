// Standalone host regression for the DX9 scissor X offset fix.
// g++ -std=c++11 -O2 -Wall -Wextra -fsanitize=undefined scissor_test.cpp -o scissor_test
#include <cassert>
#include <iostream>
#include <random>
struct Rect { int l,t,r,b; };
Rect patched(float renderX,float renderY,float renderWidthFactor,float renderHeightFactor,int scissorX1,int scissorY1,int scissorX2,int scissorY2) {
 return {int(renderX + scissorX1 * renderWidthFactor), int(renderY + scissorY1 * renderHeightFactor), int(renderX + scissorX2 * renderWidthFactor), int(renderY + scissorY2 * renderHeightFactor)};
}
int main(){
 auto p=patched(0,40,2,2,10,20,110,120);assert(p.l==20&&p.t==80&&p.r==220&&p.b==280);
 auto q=patched(40,0,2,2,10,20,110,120);assert(q.l==60&&q.t==40&&q.r==260&&q.b==240);
 std::mt19937 gen(360);std::uniform_int_distribution<int> offset(0,200),start(0,200),span(1,270),scale(1,3);
 for(int i=0;i<100000;++i){int ox=offset(gen),oy=offset(gen),x=start(gen),y=start(gen),w=span(gen),h=span(gen),sx=scale(gen),sy=scale(gen);auto a=patched(ox,oy,sx,sy,x,y,x+w,y+h);assert(a.r-a.l==w*sx);assert(a.b-a.t==h*sy);assert(a.l==ox+x*sx&&a.t==oy+y*sy);}
 std::cout<<"PASS: two asymmetric-offset examples and 100000 randomized integer-scale rectangles (host geometry only)\n";
}
