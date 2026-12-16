#version 450
// Fundo procedural animado: blobs senoidais + vinheta, equivalente ao
// comportamento medido (psbg), sem copiar o shader original.
layout(location=0) in vec4 vColor;
layout(location=1) in vec2 vUv;
layout(push_constant) uniform Push {
  float time; vec3 colorA; vec3 colorB;
} push;
layout(location=0) out vec4 outColor;
void main(){
  vec2 p=vUv*vec2(1.7778,1.0);
  float t=push.time;
  float field=0.0;
  field+=0.35*sin(p.x*3.1+t*0.21)*sin(p.y*2.7-t*0.17);
  field+=0.25*sin((p.x+p.y)*4.3-t*0.13);
  field+=0.18*sin(length(p-vec2(0.9,0.5))*6.0-t*0.31);
  float mixv=smoothstep(-0.45,0.65,field);
  vec3 col=mix(push.colorB,push.colorA,mixv);
  vec2 v=vUv-0.5;
  col*=1.0-dot(v,v)*0.9;              // vinheta medida
  outColor=vec4(col,1.0)*vColor;
}
