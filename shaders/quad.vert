#version 450
// Quad da UI: posicao em pixels do canvas 1280x720 -> NDC.
// Locations casam com o layout de vertices da platform xsdk:
// 0 posicao, 1 cor, 2 uv, 3 rect, 4 k (raio, borda, blurX, blurY).
layout(location=0) in vec2 inPos;
layout(location=1) in vec4 inColor;
layout(location=2) in vec2 inUv;
layout(location=3) in vec4 inRect;
layout(location=4) in vec4 inK;
layout(location=0) out vec4 vColor;
layout(location=1) out vec2 vUv;
layout(location=2) out vec4 vRect;
layout(location=3) out vec4 vK;
layout(location=4) out vec2 vPx;
void main(){
  vec2 ndc=vec2(inPos.x/640.0-1.0, 1.0-inPos.y/360.0);
  gl_Position=vec4(ndc,0.0,1.0);
  vColor=inColor; vUv=inUv; vRect=inRect; vK=inK; vPx=inPos;
}
