#version 120

varying vec2 vUV;
varying vec3 vNormal;
varying float vBrightness;
varying float vViewZ;

uniform vec3 u_lightDir;
uniform vec3 u_fogColor;
uniform float u_fogStart;
uniform float u_fogEnd;
uniform sampler2D u_texture;

void main() {
    vec3 n = normalize(vNormal);

    // Sun term: surfaces facing the sun get a boost, faces away fall off.
    float sun = 0.55 + 0.45 * max(dot(n, normalize(u_lightDir)), 0.0);

    vec4 tex = texture2D(u_texture, vUV);
    vec3 color = tex.rgb * vBrightness * sun;

    // Distance fog blends the terrain into the sky color.
    float fogFactor = clamp((vViewZ - u_fogStart) / (u_fogEnd - u_fogStart), 0.0, 1.0);
    color = mix(color, u_fogColor, fogFactor);

    gl_FragColor = vec4(color, 1.0);
}
