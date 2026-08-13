#version 120

attribute vec3 aPos;
attribute vec3 aNormal;
attribute vec2 aUV;
attribute float aBrightness;

uniform mat4 u_projection;
uniform mat4 u_view;

varying vec2 vUV;
varying vec3 vNormal;
varying float vBrightness;
varying float vViewZ;

void main() {
    vec4 viewPos = u_view * vec4(aPos, 1.0);
    gl_Position = u_projection * viewPos;
    vUV = aUV;
    vNormal = aNormal;
    vBrightness = aBrightness;
    vViewZ = -viewPos.z;
}
