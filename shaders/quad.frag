#version 450
// SDF de canto arredondado a partir de uv*tamanho (sem interpolador
// de posicao em pixels: menos interpoladores, mesmo resultado).
layout(location=0) in vec4 vColor;
layout(location=1) in vec2 vUv;
layout(location=2) in vec4 vRect;
layout(location=3) in vec4 vK;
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
  if(vK.x>0.0){
    vec2 local=vUv*vRect.zw;
    float r=min(vK.x,6.0);
    r=min(r,min(vRect.z,vRect.w)*0.5);
    float d=sdfRoundRect(local-vRect.zw*0.5,vRect.zw*0.5,r);
    c.a*=clamp(0.5-d,0.0,1.0);
  }
  outColor=c;
}
