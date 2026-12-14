#version 330

// One Jump Flood pass. Look at 9 neighbours `uStep` pixels away and keep the
// seed that is closest to this pixel. Running this with steps N/2, N/4 ... 1
// gives every pixel (approximately) its nearest solid pixel: a distance field.

uniform sampler2D uPrev;    // rg = nearest seed position, or -1
uniform int       uStep;
uniform ivec2     uSize;

out vec4 finalColor;

void main()
{
    vec2  p        = gl_FragCoord.xy;
    vec2  best     = vec2(-1.0);
    float bestDist = 1e20;

    for (int y = -1; y <= 1; ++y)
    for (int x = -1; x <= 1; ++x)
    {
        ivec2 q = ivec2(p) + ivec2(x, y) * uStep;
        if (any(lessThan(q, ivec2(0))) || any(greaterThanEqual(q, uSize)))
            continue;

        vec2 seed = texelFetch(uPrev, q, 0).xy;
        if (seed.x < 0.0)
            continue;

        vec2  d    = p - seed;
        float dist = dot(d, d);
        if (dist < bestDist)
        {
            bestDist = dist;
            best     = seed;
        }
    }

    finalColor = vec4(best, 0.0, 1.0);
}
