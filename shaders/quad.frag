#version 450
// SDF de retangulo arredondado + borda + blur (4 taps), reimplementado
// a partir do comportamento medido no Series360.
layout(location=0) in vec4 vColor;
layout(location=1) in vec2 vUv;
layout(location=2) in vec4 vRect;
layout(location=3) in vec4 vK;
layout(location=4) in vec2 vPx;
layout(set=0,binding=0) uniform sampler2D tex;
layout(location=0) out vec4 outColor;
float sdfRoundRect(vec2 p,vec2 halfSize,float r){
  vec2 d=abs(p)-halfSize+r;
  return length(max(d,vec2(0.0)))+min(max(d.x,d.y),0.0)-r;
}
void main(){
  vec4 c;
  if(vK.z>0.0&&vK.w<0.0){
    c=(texture(tex,vUv+vec2( vK.z,-vK.w))+texture(tex,vUv+vec2(-vK.z,-vK.w))
      +texture(tex,vUv+vec2( vK.z, vK.w))+texture(tex,vUv+vec2(-vK.z, vK.w)))*0.25;
  }else{
    c=texture(tex,vUv);
  }
  c*=vColor;
  if(vK.x>0.0||vK.y>0.0){
    vec2 center=vRect.xy+vRect.zw*0.5;
    float d=sdfRoundRect(vPx-center,vRect.zw*0.5,vK.x);
    float alpha=clamp(0.5-d,0.0,1.0);
    if(vK.y>0.0) alpha*=clamp(0.5-abs(d+vK.y*0.5)+vK.y*0.5,0.0,1.0);
    c.a*=alpha;
  }
  outColor=c;
}
