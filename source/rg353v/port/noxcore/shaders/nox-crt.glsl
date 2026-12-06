/*
    nox-crt - scanlines and an aperture mask for a 640 x 480 picture shown 1:1 (NoX Core on a
    640 x 480 handheld). RetroArch legacy GLSL format (one pass).

    Scanlines: every other screen line darkened (a 240-line CRT's look on 480 lines), less on
    bright pixels, as a CRT's bright lines bloom. Mask: every other column darkened, as
    zfast_crt's, faded on bright pixels. Brightness makes up for both.
*/

#pragma parameter SCANLINES "Scanline Strength" 0.35 0.0 1.0 0.05
#pragma parameter SCAN_FADE "Scanline Fade (Bright)" 0.5 0.0 1.0 0.05
#pragma parameter MASK_DARK "Mask Strength" 0.5 0.0 1.0 0.05
#pragma parameter MASK_FADE "Mask Fade (Bright)" 1.0 0.0 1.0 0.05
#pragma parameter BRIGHTNESS "Brightness" 1.15 0.5 2.0 0.05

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
uniform float SCANLINES;
uniform float SCAN_FADE;
uniform float MASK_DARK;
uniform float MASK_FADE;
uniform float BRIGHTNESS;
#else
#define SCANLINES 0.35
#define SCAN_FADE 0.5
#define MASK_DARK 0.5
#define MASK_FADE 1.0
#define BRIGHTNESS 1.15
#endif

void main()
{
    vec3 c = texture2D(Texture, vTex).rgb;
    float lum = dot(c, vec3(0.299, 0.587, 0.114));
    float oddLine = mod(floor(gl_FragCoord.y), 2.0);
    float scan = 1.0 - oddLine * SCANLINES * (1.0 - SCAN_FADE * lum);
    float evenColumn = 1.0 - mod(floor(gl_FragCoord.x), 2.0);
    float mask = 1.0 - evenColumn * MASK_DARK * (1.0 - MASK_FADE * lum);
    gl_FragColor = vec4(clamp(c * scan * mask * BRIGHTNESS, 0.0, 1.0), 1.0);
}

#endif
