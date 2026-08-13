#version 120

varying vec2 vUV;
varying vec4 vColor;

uniform sampler2D u_tex;
uniform int u_useTexture;

void main() {
    vec4 tex = texture2D(u_tex, vUV);
    gl_FragColor = vColor * mix(vec4(1.0), tex, float(u_useTexture));
}
