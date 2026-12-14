#version 330

// Builds one cascade and merges the cascade above it into it.
//
// Cascade n:
//   probe spacing   = uBaseSpacing * 2^n          (half as many probes per axis each level)
//   direction count = 4^(n+1)                     (4x as many rays each level)
//   ray interval    = [l0*(4^n - 1)/3, l0*(4^(n+1) - 1)/3]   (each interval is 4x longer)
//
// Texture layout is "direction first": the texture is split into a
// dirBlock x dirBlock grid of tiles, one tile per direction, and each tile
// holds every probe of the cascade for that direction.
//
// Each texel stores vec4(radiance.rgb, visibility):
//   visibility = 1 -> the ray hit nothing in its interval (light from farther away can pass)
//   visibility = 0 -> the ray hit something (it blocks everything behind it)

uniform sampler2D uScene;        // rgb = emission, a > 0 means solid
uniform sampler2D uJfa;          // rg = nearest solid pixel
uniform sampler2D uUpper;        // cascade n + 1 (unused for the top cascade)

uniform vec2  uResolution;       // scene size in pixels
uniform int   uCascade;          // n
uniform int   uCascadeCount;
uniform float uBaseSpacing;      // probe spacing of cascade 0 in pixels
uniform float uBaseInterval;     // l0: ray length of cascade 0 in pixels
uniform float uEmission;         // brightness multiplier for emitters
uniform ivec2 uTileSize;         // probes per axis in cascade n
uniform ivec2 uUpperTileSize;    // probes per axis in cascade n + 1

out vec4 finalColor;

const float TAU = 6.28318530718;

// Distance from p to the nearest solid pixel; also returns that pixel.
float SceneDistance(vec2 p, out vec2 nearest)
{
    nearest = texelFetch(uJfa, ivec2(p), 0).xy;
    if (nearest.x < 0.0)
        return 1e6;                          // the scene is completely empty
    return distance(p, nearest);
}

// Sphere-march one ray over [tStart, tEnd].
vec4 March(vec2 origin, vec2 dir, float tStart, float tEnd)
{
    float t = tStart;
    for (int i = 0; i < 64 && t < tEnd; ++i)
    {
        vec2 p = origin + dir * t;
        if (any(lessThan(p, vec2(0.0))) || any(greaterThanEqual(p, uResolution)))
            break;                           // left the screen: nothing to hit

        vec2  nearest;
        float d = SceneDistance(p, nearest);
        if (d < 1.0)
        {
            vec3 emission = texelFetch(uScene, ivec2(nearest), 0).rgb * uEmission;
            return vec4(emission, 0.0);      // hit: opaque
        }
        // The nearest solid pixel's edge is at least (d - 0.71) away, so this
        // step cannot jump over a wall.
        t += d - 0.5;
    }
    return vec4(0.0, 0.0, 0.0, 1.0);         // miss: transparent
}

// Read one probe of the upper cascade, in a given upper direction.
vec4 FetchUpper(ivec2 probe, int dir, int dirBlock)
{
    probe = clamp(probe, ivec2(0), uUpperTileSize - 1);
    ivec2 tile = ivec2(dir % dirBlock, dir / dirBlock);
    return texelFetch(uUpper, tile * uUpperTileSize + probe, 0);
}

// Each ray of cascade n splits into 4 rays of cascade n+1. Average those 4,
// each bilinearly interpolated from the 4 upper probes around this probe.
vec4 Merge(vec4 near, vec2 probePos, int dirIndex)
{
    int   n             = uCascade;
    float upperSpacing  = uBaseSpacing * float(2 << n);
    int   upperDirBlock = 4 << n;

    vec2  g    = probePos / upperSpacing - 0.5;  // position in the upper probe grid
    ivec2 base = ivec2(floor(g));
    vec2  w    = g - vec2(base);

    vec4 far = vec4(0.0);
    for (int k = 0; k < 4; ++k)
    {
        int  d   = dirIndex * 4 + k;
        vec4 s00 = FetchUpper(base,               d, upperDirBlock);
        vec4 s10 = FetchUpper(base + ivec2(1, 0), d, upperDirBlock);
        vec4 s01 = FetchUpper(base + ivec2(0, 1), d, upperDirBlock);
        vec4 s11 = FetchUpper(base + ivec2(1, 1), d, upperDirBlock);
        far += mix(mix(s00, s10, w.x), mix(s01, s11, w.x), w.y);
    }
    far *= 0.25;

    // Light from far away only counts if the near interval didn't block it.
    return vec4(near.rgb + near.a * far.rgb, near.a * far.a);
}

void main()
{
    int   n        = uCascade;
    ivec2 texel    = ivec2(gl_FragCoord.xy);
    int   dirBlock = 2 << n;                    // 2^(n+1)
    int   dirCount = dirBlock * dirBlock;       // 4^(n+1)

    ivec2 tile     = texel / uTileSize;
    ivec2 probe    = texel - tile * uTileSize;
    int   dirIndex = tile.x + tile.y * dirBlock;

    float spacing  = uBaseSpacing * float(1 << n);
    vec2  probePos = (vec2(probe) + 0.5) * spacing;

    float angle = (float(dirIndex) + 0.5) * TAU / float(dirCount);
    vec2  dir   = vec2(cos(angle), sin(angle));

    float scale  = float(1 << (2 * n));         // 4^n
    float tStart = uBaseInterval * (scale - 1.0) / 3.0;
    float tEnd   = uBaseInterval * (scale * 4.0 - 1.0) / 3.0;
    bool  isTop  = n == uCascadeCount - 1;
    if (isTop)
        tEnd = 2.0 * length(uResolution);       // the top cascade sees to infinity

    vec4 radiance = March(probePos, dir, tStart, tEnd);
    if (!isTop && radiance.a > 0.0)
        radiance = Merge(radiance, probePos, dirIndex);

    finalColor = radiance;
}
