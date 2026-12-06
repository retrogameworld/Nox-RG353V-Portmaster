/*
    nox-colour - NoX Core's Softer Reds (Options > Advanced > More): strongly red colours (blood, the health
    tube, red robes, fire's deepest red) a little darker, the rest left as it is. A handheld's screen shows
    the game's reds more vividly than a PC monitor; the colours themselves are the original's.
    RetroArch legacy GLSL format (one pass).

    How red a pixel is: how far its red channel stands above the other two, over its red (0 grey or any
    other colour, 1 pure red). The red channel is lowered by RED_SOFTEN times that, and the pixel eased
    toward its own grey by RED_DESATURATE times it: a pure red loses RED_SOFTEN of its red; skin tones
    (red only a little above green) hardly change.
*/

#pragma parameter RED_SOFTEN "Red Darkening" 0.22 0.0 0.6 0.02
#pragma parameter RED_DESATURATE "Red Desaturation" 0.12 0.0 0.6 0.02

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

#ifdef PARAMETER_UNIFORM
uniform float RED_SOFTEN;
uniform float RED_DESATURATE;
#else
#define RED_SOFTEN 0.22
#define RED_DESATURATE 0.12
#endif

void main()
{
    vec3 c = texture2D(Texture, vTex).rgb;
    float redness = clamp((c.r - max(c.g, c.b)) / max(c.r, 0.001), 0.0, 1.0);
    c.r *= 1.0 - RED_SOFTEN * redness;
    float grey = dot(c, vec3(0.299, 0.587, 0.114));
    c = mix(c, vec3(grey), RED_DESATURATE * redness);
    gl_FragColor = vec4(c, 1.0);
}

#endif
