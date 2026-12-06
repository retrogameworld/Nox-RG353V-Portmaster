/*
    nox-bloom, pass 1 of 3: the picture's bright parts at a quarter of its size (NoX Core's Bloom,
    Options > Advanced > More, with Battery Saver). RetroArch legacy GLSL format.
    Four bilinear taps cover each 4 x 4 block, so a lone bright spark doesn't flicker in and out.
    What's under BLOOM_THRESHOLD is dropped; BLOOM_KNEE eases it in above that.
*/

#pragma parameter BLOOM_THRESHOLD "Bloom Threshold" 0.60 0.0 1.0 0.05
#pragma parameter BLOOM_KNEE "Bloom Knee" 0.25 0.01 1.0 0.05

#if defined(VERTEX)

attribute vec4 VertexCoord;
attribute vec4 TexCoord;
varying vec2 vTex;
uniform mat4 MVPMatrix;

void main()
{
    gl_Position = MVPMatrix * VertexCoord;
    vTex = TexCoord.xy;
}

#elif defined(FRAGMENT)

#ifdef GL_ES
precision mediump float;
#endif

varying vec2 vTex;
uniform sampler2D Texture;
uniform vec2 TextureSize;

#ifdef PARAMETER_UNIFORM
uniform float BLOOM_THRESHOLD;
uniform float BLOOM_KNEE;
#else
#define BLOOM_THRESHOLD 0.60
#define BLOOM_KNEE 0.25
#endif

void main()
{
    vec2 t = 1.0 / TextureSize;
    vec3 c = 0.25 * (texture2D(Texture, vTex + vec2(-t.x, -t.y)).rgb + texture2D(Texture, vTex + vec2(t.x, -t.y)).rgb +
                     texture2D(Texture, vTex + vec2(-t.x, t.y)).rgb + texture2D(Texture, vTex + vec2(t.x, t.y)).rgb);
    float bright = max(c.r, max(c.g, c.b));
    float keep = smoothstep(BLOOM_THRESHOLD, BLOOM_THRESHOLD + BLOOM_KNEE, bright);
    gl_FragColor = vec4(c * keep, 1.0);
}

#endif
