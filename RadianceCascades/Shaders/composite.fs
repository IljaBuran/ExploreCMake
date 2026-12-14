#version 330

// Final pass: turn cascade 0 into light per pixel and draw it to the screen.

uniform sampler2D uScene;
uniform sampler2D uJfa;
uniform sampler2D uCascade0;

uniform ivec2 uTileSize;       // probes per axis in cascade 0
uniform float uBaseSpacing;
uniform float uEmission;
uniform int   uView;           // 0 = lit scene, 1 = light only, 2 = distance field, 3 = cascade texture

// Debug view 3: show one cascade's raw texture stretched over the screen.
uniform sampler2D uDebug;      // the cascade to show
uniform ivec2 uDebugSize;      // its texture size
uniform vec2  uScreenSize;
uniform int   uDebugAlpha;     // 0 = show radiance (rgb), 1 = show visibility (a)

out vec4 finalColor;

vec4 FetchProbe(ivec2 probe, int dir)
{
    probe = clamp(probe, ivec2(0), uTileSize - 1);
    ivec2 tile = ivec2(dir % 2, dir / 2);
    return texelFetch(uCascade0, tile * uTileSize + probe, 0);
}

void main()
{
    vec2  p     = gl_FragCoord.xy;
    vec4  scene = texelFetch(uScene, ivec2(p), 0);

    if (uView == 3)
    {
        // Map the screen pixel to a texel of the cascade texture (both y-up).
        ivec2 texel = ivec2(p * vec2(uDebugSize) / uScreenSize);
        vec4  v     = texelFetch(uDebug, texel, 0);
        vec3  c     = uDebugAlpha == 1 ? vec3(v.a)    // white = ray saw nothing, black = blocked
                                       : pow(clamp(v.rgb, 0.0, 1.0), vec3(1.0 / 2.2));
        finalColor  = vec4(c, 1.0);
        return;
    }

    if (uView == 2)
    {
        vec2  nearest = texelFetch(uJfa, ivec2(p), 0).xy;
        float d       = nearest.x < 0.0 ? 1e6 : distance(p, nearest);
        float bands   = 0.5 + 0.5 * cos(d * 0.3);
        finalColor    = vec4(vec3(exp(-d * 0.01)) * (0.75 + 0.25 * bands), 1.0);
        return;
    }

    
    // Fluence = average of the 4 directions, bilinear between the 4 nearest probes.
    vec2  g    = p / uBaseSpacing - 0.5;
    ivec2 base = ivec2(floor(g));
    vec2  w    = g - vec2(base);

    vec3 light = vec3(0.0);
    for (int d = 0; d < 4; ++d)
    {
        vec4 s00 = FetchProbe(base,               d);
        vec4 s10 = FetchProbe(base + ivec2(1, 0), d);
        vec4 s01 = FetchProbe(base + ivec2(0, 1), d);
        vec4 s11 = FetchProbe(base + ivec2(1, 1), d);
        light += mix(mix(s00, s10, w.x), mix(s01, s11, w.x), w.y).rgb;
    }
    light *= 0.25;

    vec3 color = light;
    if (uView == 0 && scene.a > 0.0)
    {
        // Emitters show their own colour; walls (black) get a faint tint so you can see them.
        color = scene.rgb * uEmission + vec3(0.06);
    }

    color = pow(clamp(color, 0.0, 1.0), vec3(1.0 / 2.2));  // linear -> roughly sRGB
    finalColor = vec4(color, 1.0);
}
