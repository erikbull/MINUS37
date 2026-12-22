// Standalone generator for the tiled first-person materials. Run in Intermediate/Gear.
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <cstdio>
#include <vector>
#include <string>
using namespace std;
float hash2(int x,int y,int n,int seed=0){
 uint32_t v=uint32_t(x&(n-1))*0x57b49543u+uint32_t(y&(n-1))*0x83492791u+uint32_t(seed)*131u;
 v^=v>>16;v*=0x7feb352du;v^=v>>15;v*=0x846ca68bu;v^=v>>16;
 return (v&65535)/32767.5f-1;
}
float noise(float u,float v,int n){
 u*=n;v*=n;int x=int(floor(u)),y=int(floor(v));
 float a=u-x,b=v-y;a*=a*(3-2*a);b*=b*(3-2*b);
 return lerp(lerp(hash2(x,y,n),hash2(x+1,y,n),a),lerp(hash2(x,y+1,n),hash2(x+1,y+1,n),a),b);
}
float grain(float u,float v,int n){
 u*=n;v*=n;
 float d1=9,d2=9;
 for(int y=int(floor(v))-1;y<=int(floor(v))+1;y++)
 for(int x=int(floor(u))-1;x<=int(floor(u))+1;x++){
  float a=x+.5f+.46f*hash2(x,y,n,12)-u,b=y+.5f+.46f*hash2(x,y,n,39)-v,r=a*a+b*b;
  if(r<d1){d2=d1;d1=r;}else if(r<d2)d2=r;
 }
 return min(1.f,(sqrt(d2)-sqrt(d1))*4);
}
void save(const string& name,int n,const vector<unsigned char>& b){
 unsigned char h[18]={0,0,2};h[13]=h[15]=n/256;h[16]=24;h[17]=32;
 auto* f=fopen((name+".tga").c_str(),"wb");if(!f)exit(1);
 fwrite(h,1,18,f);fwrite(b.data(),1,b.size(),f);fclose(f);
}
int main(){
 const char* names[]={"Leather","Steel","Oak","Canvas"};
 for(int k=0;k<4;k++){
  int n=k?1024:2048;
  vector<float> height(n*n);
  vector<unsigned char> map(3*n*n),normal(map.size());
  auto byteval=[](float x){return (unsigned char)round(clamp(x,0.f,1.f)*255);};
  for(int j=0;j<n;j++)for(int i=0;i<n;i++){
   float u=float(i)/n,v=float(j)/n;
   float a=noise(u,v,8),b=noise(u,v,32),c=noise(u,v,128),d=noise(u,v,512),e=hash2(i,j,n,53);
   float h=0,l=0,r=0;
   if(k==0){
    float p=u+.006f*b+.0017f*c+.00042f*d,q=v+.009f*a+.0021f*c+.00055f*d;
    float cell=grain(p,q,128),lines=grain(q,p,32);
    float wear=clamp(.28f+.42f*a+.39f*b+.27f*c+.14f*d,0.f,1.f);
    float cracks=max(0.f,1-abs(noise(p,q,16)+.13f*c)*15);
    h=.62f*cell+.34f*lines+.32f*c+.61f*b+.15f*d+.075f*e-.42f*cracks;
    l=.32f+.23f*cell+.11f*lines+.31f*wear+.1f*d+.1f*e-.16f*cracks;
    r=.75f-.31f*wear-.13f*cell+.09f*c+.074f*e+.14f*cracks;
   }else if(k==1){
    float brush=noise(u/8,v,512),cut=max(0.f,1-abs(noise(u+.13f*v,v,64)+.09f*d)*28);
    float pit=max(0.f,(c+.55f*d+.12f*b)-.77f);
    l=.59f+.11f*a+.09f*b+.087f*brush+.13f*e+.29f*cut-.47f*pit;
    h=.035f*brush+.071f*e-.24f*cut-.33f*pit;
    r=.46f+.13f*b+.09f*a+.095f*e-.14f*cut;
   }else if(k==2){
    float rings=6.283185f*(32*v+1.6f*noise(u,v,4)+a+.22f*b+.04f*c);
    float fibre=noise(u/8,v,512);
    l=.58f+.16f*sin(rings)+.07f*sin(4*rings)+.16f*fibre+.11f*a+.06f*e;
    h=.12f*l+.035f*e+.047f*fibre;r=.52f+.12f*a+.05f*d;
   }else{
    float warp=sin(u*804.2477f),weft=sin(v*804.2477f);
    h=.43f*warp*weft+.15f*warp+.08f*e;l=.51f+h*.42f+.13f*b+.12f*e;r=.78f+h*.13f;
   }
   int p=i+n*j;height[p]=h;map[p*3]=byteval(.92f+.08f*h);map[p*3+1]=byteval(r);map[p*3+2]=byteval(l);
  }
  auto at=[&](int i,int j){return height[(i&(n-1))+n*(j&(n-1))];};
  for(int j=0;j<n;j++)for(int i=0;i<n;i++){
   int p=3*(i+j*n);
   float x=(at(i-1,j)-at(i+1,j))*.68f,y=(at(i,j-1)-at(i,j+1))*.68f,s=.5f/sqrt(1+x*x+y*y);
   normal[p]=byteval(.5f+s);normal[p+1]=byteval(.5f+y*s);normal[p+2]=byteval(.5f+x*s);
  }
  save(string(names[k])+"Masks",n,map);save(string(names[k])+"Normal",n,normal);
 }
}
