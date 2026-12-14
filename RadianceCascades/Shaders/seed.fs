#version 330

// Jump Flood step 0: every solid pixel becomes a "seed" that stores its own
// position. Empty pixels store -1 (no seed known yet).

uniform sampler2D uScene;   // rgb = emission, a > 0 means solid

out vec4 finalColor;

void main()
{
    vec4 scene = texelFetch(uScene, ivec2(gl_FragCoord.xy), 0);
    finalColor = scene.a > 0.0 ? vec4(gl_FragCoord.xy, 0.0, 1.0)
                               : vec4(-1.0, -1.0, 0.0, 1.0);
}
