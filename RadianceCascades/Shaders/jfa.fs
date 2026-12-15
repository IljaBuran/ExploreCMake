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
    vec2  pixelPos          = gl_FragCoord.xy;   // current pixel's centre
    vec2  closestSeed       = vec2(-1.0);        // -1 = no seed found yet
    float closestSeedDistSq = 1e20;              // squared: no sqrt needed to compare

    for (int offsetY = -1; offsetY <= 1; ++offsetY)
    {
        for (int offsetX = -1; offsetX <= 1; ++offsetX)
        {
            ivec2 neighbourPixel = ivec2(pixelPos) + ivec2(offsetX, offsetY) * uStep;
            if (
                any(lessThan(neighbourPixel, ivec2(0))) || any(greaterThanEqual(neighbourPixel, uSize))
            )
            {
                continue;
            }
    
            vec2 neighbourSeed = texelFetch(uPrev, neighbourPixel, 0).xy;
            if (neighbourSeed.x < 0.0)
                continue;
    
            vec2  toSeed     = pixelPos - neighbourSeed;
            float seedDistSq = dot(toSeed, toSeed);
            if (seedDistSq < closestSeedDistSq)
            {
                closestSeedDistSq = seedDistSq;
                closestSeed       = neighbourSeed;
            }
        }
    }

    finalColor = vec4(closestSeed, 0.0, 1.0);
}
