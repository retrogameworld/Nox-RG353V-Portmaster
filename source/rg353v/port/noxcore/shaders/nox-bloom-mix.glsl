/*
    nox-bloom, pass 3 of 3: the blurred bright parts added over the original picture (OrigTexture),
    BLOOM_STRENGTH of them. RetroArch legacy GLSL format.
    (The original is read the other way up from the passes' own targets: v 0 its top row.)
*/

#pragma parameter BLOOM_STRENGTH "Bloom Strength" 0.70 0.0 2.0 0.05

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
uniform sampler2D OrigTexture;

#ifdef PARAMETER_UNIFORM
uniform float BLOOM_STRENGTH;
#else
#define BLOOM_STRENGTH 0.70
#endif

void main()
{
    vec3 original = texture2D(OrigTexture, vec2(vTex.x, 1.0 - vTex.y)).rgb;
    vec3 glow = texture2D(Texture, vTex).rgb;
    // Added, then eased back under 1 (a screen blend): bright areas glow without washing out to white.
    gl_FragColor = vec4(1.0 - (1.0 - original) * (1.0 - clamp(glow * BLOOM_STRENGTH, 0.0, 1.0)), 1.0);
}

#endif
