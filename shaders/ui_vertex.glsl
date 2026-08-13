#version 120

attribute vec2 aPos;
attribute vec2 aUV;
attribute vec4 aColor;

uniform vec2 u_viewport;

varying vec2 vUV;
varying vec4 vColor;

void main() {
    vec2 ndc = (aPos / u_viewport) * 2.0 - 1.0;
    gl_Position = vec4(ndc.x, -ndc.y, 0.0, 1.0);
    vUV = aUV;
    vColor = aColor;
}
