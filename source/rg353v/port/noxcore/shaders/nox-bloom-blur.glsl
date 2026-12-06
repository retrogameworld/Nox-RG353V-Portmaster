/*
    nox-bloom, pass 2 of 3: the bright parts blurred both ways at once, at a quarter of the picture's
    size: 9 bilinear taps in a 3 x 3 grid (weights 1 2 1 / 2 4 2 / 1 2 1), BLOOM_SPREAD texels apart - each
    tap already averages 2 x 2, so it reaches about 3 texels (12 screen pixels) each way. One pass instead of
    a sideways and an up-and-down one: one target less a frame. RetroArch legacy GLSL format.
*/

#pragma parameter BLOOM_SPREAD "Bloom Spread" 2.0 0.5 4.0 0.25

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
uniform float BLOOM_SPREAD;
#else
#define BLOOM_SPREAD 2.0
#endif

void main()
{
    vec2 d = BLOOM_SPREAD / TextureSize;
    vec3 c = texture2D(Texture, vTex).rgb * 4.0;
    c += (texture2D(Texture, vTex + vec2(d.x, 0.0)).rgb + texture2D(Texture, vTex - vec2(d.x, 0.0)).rgb +
          texture2D(Texture, vTex + vec2(0.0, d.y)).rgb + texture2D(Texture, vTex - vec2(0.0, d.y)).rgb) * 2.0;
    c += texture2D(Texture, vTex + d).rgb + texture2D(Texture, vTex - d).rgb +
         texture2D(Texture, vTex + vec2(d.x, -d.y)).rgb + texture2D(Texture, vTex + vec2(-d.x, d.y)).rgb;
    gl_FragColor = vec4(c / 16.0, 1.0);
}

#endif
