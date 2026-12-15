#version 330

uniform sampler2D uScene;   // rgb = emission, a > 0 means solid

out vec4 finalColor;

void main()
{
    // get texel from scene texture
    vec4 scene = texelFetch(
        uScene,                 // scene texture 
        ivec2(gl_FragCoord.xy), // coordinates 
        0);                     // lod
    
    // if wall or light, write it's own pixel center inside RG values
    // else (nothing) write -1,-1 to RG values 
    finalColor = scene.a > 0.0 ? vec4(gl_FragCoord.xy, 0.0, 1.0)
                               : vec4(-1.0, -1.0, 0.0, 1.0);
}
