// Tumbling fragments, backlit facets and trails
void shards(vector<C>&scene,float s){
 if(s<2||s>37)return;
 for(int i=0;i<175;i++){
  int id=i*125+371;
  float a=rd(id)*TAU,age=s-2-rd(id+1)*8.5f;
  float dur=14+rd(id+4)*18;
  if(age<0||age>dur)continue;
  float v=6+33*rd(id+2);
  float r=14+rd(id+3)*123+v*age/(1+.024f*age);
  V dir=polar(a);
  V p=V{273,472}+dir*r+V{0,(.24f*age-4)*age};
  V vel=dir*(v/sq(1+.024f*age))+V{0,.48f*age-4};
  float spin=(.12f+rd(id+6)*.33f)*age*(i%2?-1:1);
  float psi=a+spin;
  float L=(1.6f+sq(sq(rd(id+5)))*14)*(.83f+age*.027f);
  float D=.4f+L*(.22f+.48f*abs(cosf(spin+a)));
  float alpha=sm(0,2,age)*sm(dur,dur-6,age);
  int bound=int((L*1.24f+v*.28f+2)*S);
  V axis=polar(psi),N=axis.perp();
  for(int y=max(0,int(p.y*S)-bound);y<=min(H-1,int(p.y*S)+bound);y++)
   for(int x=max(0,int(p.x*S)-bound);x<=min(W-1,int(p.x*S)+bound);x++){
    V q=V{(x+.5f)/S,(y+.5f)/S}-p;
    C color{};
    float opacity=0;
    for(int m=0;m<5;m++){
     V z=q+vel*((m-2)*.057f);
     float u=z.dot(axis)/L,t=z.dot(N)/D;
     float g=max(max(abs(u-.28f*t)-.87f,abs(t+.17f*u)-.87f),max(.73f*u+.83f*t-.93f,-.9f*u-.76f*t-.86f));
     if(g>0)continue;
     float side=sat(-z.dot(dir)/L);
     float fog=sm(2,15,s);
     C bkg=mix(C{.039f,.009f,.086f},C{.19f,.115f,.36f},sm(-1,1,t+u*.28f))*(.5f+rd(id+9));
     C clr=bkg*(.49f+.5f*fog);
     if(u+.24f*t>.31f)clr+=uv*(.29f*max(0.f,cosf(spin)));
     if(t>-.24f&&u<.12f)clr=clr*.67f;
     C flame=i%4?lilac:C{1,.45,.19};
     clr+=flame*(side*sm(-.35f,.0f,g)*1.42f+side*.17f);
     opacity+=.2f;color+=clr*.2f;
    }
    int idx=y*W+x;
    scene[idx]=scene[idx]*(1-opacity*alpha)+color*alpha;
   }
 }
}
