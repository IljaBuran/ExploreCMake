// 2D Radiance Cascades with raylib.
//
// Every frame:
//   1. Draw the scene (walls + lights) into a render texture.
//   2. Jump Flood that scene into a distance field, so rays can sphere-march.
//   3. Build the cascades from the top (long rays, few probes) down to
//      cascade 0 (short rays, many probes), merging each into the one below.
//   4. Composite: average cascade 0's directions per pixel and draw to screen.
//
// All GPU passes address pixels with gl_FragCoord + texelFetch, so they never
// touch raylib's "render textures are upside down" convention. Only drawing a
// render texture with raylib's DrawTexture* needs the flip (see BuildScene).

#include <Common.hpp>
#include <raylib.h>
#include <rlgl.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <string>
#include <vector>

constexpr i32 SCREEN_WIDTH{ 1920 };
constexpr i32 SCREEN_HEIGHT{ 1080 };

constexpr f32 BASE_SPACING{ 2.0f };   // cascade 0 places a probe every 2 pixels
constexpr f32 BASE_INTERVAL{ 2.0f };  // cascade 0 rays are 2 pixels long

// ---------------------------------------------------------------------------
// Shaders
// ---------------------------------------------------------------------------

struct Shaders
{
    Shader seed{};
    Shader jfa{};
    Shader cascade{};
    Shader composite{};
};

static Shader LoadFragment(const char* name, Shader fallback)
{
    Shader s{ LoadShader(nullptr, TextFormat("%s/%s", SHADER_DIR, name)) };
    if (s.id == rlGetShaderIdDefault())
    {
        // Compile error: raylib already logged it. Keep the old shader running.
        TraceLog(LOG_WARNING, "Keeping previous version of %s", name);
        return fallback;
    }
    if (fallback.id != 0)
        UnloadShader(fallback);
    return s;
}

static void LoadShaders(Shaders& s)
{
    s.seed      = LoadFragment("seed.fs", s.seed);
    s.jfa       = LoadFragment("jfa.fs", s.jfa);
    s.cascade   = LoadFragment("cascade.fs", s.cascade);
    s.composite = LoadFragment("composite.fs", s.composite);
}
// Small helpers so passes read like "set this uniform to that value".

static void SetI(Shader s, const char* name, i32 v)            { SetShaderValue(s, GetShaderLocation(s, name), &v, SHADER_UNIFORM_INT); }
static void SetF(Shader s, const char* name, f32 v)            { SetShaderValue(s, GetShaderLocation(s, name), &v, SHADER_UNIFORM_FLOAT); }
static void SetV2(Shader s, const char* name, f32 x, f32 y)    { f32 v[2]{ x, y }; SetShaderValue(s, GetShaderLocation(s, name), v, SHADER_UNIFORM_VEC2); }
static void SetIV2(Shader s, const char* name, i32 x, i32 y)   { i32 v[2]{ x, y }; SetShaderValue(s, GetShaderLocation(s, name), v, SHADER_UNIFORM_IVEC2); }
static void SetTex(Shader s, const char* name, Texture2D t)    { SetShaderValueTexture(s, GetShaderLocation(s, name), t); }

// Run `shader` over every pixel of `target`. `setUniforms` runs after the
// shader is bound (raylib forgets sampler bindings whenever it flushes, so
// textures have to be set right before drawing).
template <typename F>
static void RunPass(RenderTexture2D target, Shader shader, F&& setUniforms)
{
    BeginTextureMode(target);
    rlDisableColorBlend();               // write results as-is, alpha included
    BeginShaderMode(shader);
    setUniforms();
    DrawRectangle(0, 0, target.texture.width, target.texture.height, WHITE);
    EndShaderMode();                     // flushes the draw while blending is still off
    rlEnableColorBlend();
    EndTextureMode();
}

// ---------------------------------------------------------------------------
// Cascades
// ---------------------------------------------------------------------------

struct Cascade
{
    i32 tileW{}, tileH{};                // probes per axis
    RenderTexture2D target{};
};

static std::vector<Cascade> CreateCascades(i32 width, i32 height)
{
    // Enough cascades that the last interval reaches across the whole screen.
    const f32 diagonal{ std::sqrt(static_cast<f32>(width * width + height * height)) };
    i32 count{ 1 };
    while (BASE_INTERVAL * (std::pow(4.0f, static_cast<f32>(count)) - 1.0f) / 3.0f < diagonal)
    {
        ++count;
    }

    std::vector<Cascade> cascades(count);
    for (i32 n{ 0 }; n < count; ++n)
    {
        const i32 spacing{ static_cast<i32>(BASE_SPACING) << n };
        const i32 dirBlock{ 2 << n };    // sqrt of direction count
        Cascade& c{ cascades[n] };
        c.tileW  = (width  + spacing - 1) / spacing;
        c.tileH  = (height + spacing - 1) / spacing;
        // Half floats: radiance can go above 1.0 (HDR) without banding.
        c.target = LoadRenderTextureEx(c.tileW * dirBlock, c.tileH * dirBlock,
                                       PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
        TraceLog(LOG_INFO, "Cascade %d: %dx%d probes, %d rays each, texture %dx%d",
                 n, c.tileW, c.tileH, dirBlock * dirBlock,
                 c.target.texture.width, c.target.texture.height);
    }
    return cascades;
}

// ---------------------------------------------------------------------------
// Scene painting
// ---------------------------------------------------------------------------

struct Paint
{
    static constexpr std::array<Color, 5> lightColors{
        Color{ 255, 200, 120, 255 },     // warm white
        Color{ 255,  60,  40, 255 },     // red
        Color{  60, 255,  90, 255 },     // green
        Color{  70, 120, 255, 255 },     // blue
        Color{ 255, 255, 255, 255 },     // white
    };

    RenderTexture2D canvas{};            // persistent walls + painted lights
    i32 colorIndex{ 0 };
    f32 brush{ 14.0f };
    bool mouseLight{ true };
    Vector2 lastMouse{};
};

static void DrawStroke(Vector2 from, Vector2 to, f32 radius, Color color)
{
    DrawLineEx(from, to, radius * 2.0f, color);
    DrawCircleV(from, radius, color);
    DrawCircleV(to, radius, color);
}

static void ResetCanvas(Paint& paint)
{
    BeginTextureMode(paint.canvas);
    ClearBackground(BLANK);

    // Walls are solid black: they block light and emit nothing.
    DrawRectangle(700, 200, 40, 500, BLACK);
    DrawRectangle(1150, 450, 450, 40, BLACK);
    DrawCircle(1350, 800, 90, BLACK);
    for (i32 i{ 0 }; i < 8; ++i)
        DrawRectangle(250 + i * 50, 850, 20, 120, BLACK);

    // Lights are solid and coloured.
    DrawCircle(400, 400, 35, Paint::lightColors[0]);
    DrawCircle(1500, 250, 25, Paint::lightColors[3]);
    DrawRectangle(950, 950, 300, 15, Paint::lightColors[1]);
    EndTextureMode();
}

static void UpdatePaint(Paint& paint)
{
    const Vector2 mouse{ GetMousePosition() };

    paint.brush = std::clamp(paint.brush + GetMouseWheelMove() * 2.0f, 2.0f, 80.0f);
    for (i32 i{ 0 }; i < static_cast<i32>(Paint::lightColors.size()); ++i)
        if (IsKeyPressed(KEY_ONE + i))
            paint.colorIndex = i;
    if (IsKeyPressed(KEY_SPACE)) paint.mouseLight = !paint.mouseLight;
    if (IsKeyPressed(KEY_C))
    {
        BeginTextureMode(paint.canvas);
        ClearBackground(BLANK);
        EndTextureMode();
    }
    if (IsKeyPressed(KEY_R)) ResetCanvas(paint);

    const bool erase{ IsKeyDown(KEY_LEFT_SHIFT) && IsMouseButtonDown(MOUSE_BUTTON_LEFT) };
    const bool wall{ !erase && IsMouseButtonDown(MOUSE_BUTTON_LEFT) };
    const bool light{ IsMouseButtonDown(MOUSE_BUTTON_RIGHT) };

    if (erase || wall || light)
    {
        BeginTextureMode(paint.canvas);
        if (erase)
        {
            // With blending on, drawing BLANK changes nothing, so turn it off.
            rlDisableColorBlend();
            DrawStroke(paint.lastMouse, mouse, paint.brush, BLANK);
            rlDrawRenderBatchActive();
            rlEnableColorBlend();
        }
        else
        {
            DrawStroke(paint.lastMouse, mouse, paint.brush,
                       wall ? BLACK : Paint::lightColors[paint.colorIndex]);
        }
        EndTextureMode();
    }
    paint.lastMouse = mouse;
}

static void BuildScene(RenderTexture2D scene, const Paint& paint)
{
    BeginTextureMode(scene);
    ClearBackground(BLANK);              // alpha 0 = empty space
    // Render textures are stored upside down: a negative source height flips it back.
    const Texture2D& canvas{ paint.canvas.texture };
    DrawTextureRec(canvas,
                   { 0, 0, static_cast<f32>(canvas.width), -static_cast<f32>(canvas.height) },
                   { 0, 0 }, WHITE);
    if (paint.mouseLight)
        DrawCircleV(GetMousePosition(), paint.brush, Paint::lightColors[paint.colorIndex]);
    EndTextureMode();
}

// ---------------------------------------------------------------------------
// Debug view: explain the raw cascade texture on top of it
// ---------------------------------------------------------------------------

static void DrawCascadeOverlay(const Cascade& c, i32 n, i32 cascadeCount, i32 w, i32 h)
{
    constexpr f32 PI_F{ 3.14159265f };
    const i32 dirBlock{ 2 << n };
    const i32 dirCount{ dirBlock * dirBlock };
    // The texture is stretched over the screen; these convert texels to screen pixels.
    const f32 sx{ static_cast<f32>(w) / static_cast<f32>(c.target.texture.width) };
    const f32 sy{ static_cast<f32>(h) / static_cast<f32>(c.target.texture.height) };
    const f32 tileScreenW{ c.tileW * sx };
    const f32 tileScreenH{ c.tileH * sy };
    // Texture rows count from the bottom, the screen's from the top.
    auto tileTopLeft{ [&](i32 tx, i32 ty) {
        return Vector2{ tx * tileScreenW, h - (ty + 1) * tileScreenH };
    } };

    // Tile borders (too dense to be useful past 16x16 tiles)
    if (dirBlock <= 16)
        for (i32 k{ 1 }; k < dirBlock; ++k)
        {
            DrawLineV({ k * tileScreenW, 0 }, { k * tileScreenW, static_cast<f32>(h) }, Fade(YELLOW, 0.5f));
            DrawLineV({ 0, h - k * tileScreenH }, { static_cast<f32>(w), h - k * tileScreenH }, Fade(YELLOW, 0.5f));
        }

    // An arrow per tile showing which direction its rays travel
    if (dirBlock <= 8)
        for (i32 d{ 0 }; d < dirCount; ++d)
        {
            const i32 tx{ d % dirBlock };
            const i32 ty{ d / dirBlock };
            const Vector2 tl{ tileTopLeft(tx, ty) };
            const Vector2 centre{ tl.x + tileScreenW * 0.5f, tl.y + tileScreenH * 0.5f };
            const f32 angle{ (d + 0.5f) * 2.0f * PI_F / dirCount };
            const f32 len{ std::min(tileScreenW, tileScreenH) * 0.35f };
            // y is negated: the angle is measured in y-up texture space.
            const Vector2 tip{ centre.x + std::cos(angle) * len, centre.y - std::sin(angle) * len };
            DrawLineEx(centre, tip, 3.0f, ORANGE);
            DrawCircleV(tip, 5.0f, ORANGE);
            if (dirBlock <= 4)
                DrawText(TextFormat("dir %d", d), static_cast<i32>(tl.x) + 8, static_cast<i32>(tl.y) + 8, 20, ORANGE);
        }

    // Decode the texel under the mouse, exactly like cascade.fs does
    const Vector2 mouse{ GetMousePosition() };
    const i32 texX{ static_cast<i32>(mouse.x / sx) };
    const i32 texY{ static_cast<i32>((h - mouse.y) / sy) };
    if (texX < 0 || texY < 0 || texX >= c.target.texture.width || texY >= c.target.texture.height)
        return;

    const i32 tileX{ texX / c.tileW };
    const i32 tileY{ texY / c.tileH };
    const i32 probeX{ texX - tileX * c.tileW };
    const i32 probeY{ texY - tileY * c.tileH };
    const i32 dir{ tileX + tileY * dirBlock };
    const f32 spacing{ BASE_SPACING * static_cast<f32>(1 << n) };
    const f32 angleDeg{ (dir + 0.5f) * 360.0f / dirCount };
    const f32 scale{ std::pow(4.0f, static_cast<f32>(n)) };
    const f32 tStart{ BASE_INTERVAL * (scale - 1.0f) / 3.0f };
    const f32 tEnd{ BASE_INTERVAL * (scale * 4.0f - 1.0f) / 3.0f };
    const bool top{ n == cascadeCount - 1 };

    const Vector2 tl{ tileTopLeft(tileX, tileY) };
    DrawRectangleLinesEx({ tl.x, tl.y, tileScreenW, tileScreenH }, 2.0f, GREEN);

    // std::format, not TextFormat: TextFormat reuses only 4 internal buffers.
    const std::array<std::string, 5> lines{
        std::format("texel ({}, {})", texX, texY),
        std::format("tile ({}, {})  ->  direction {} of {}, angle {:.2f} deg", tileX, tileY, dir, dirCount, angleDeg),
        std::format("probe ({}, {})  ->  screen position ({:.0f}, {:.0f}), y from bottom",
                    probeX, probeY, (probeX + 0.5f) * spacing, (probeY + 0.5f) * spacing),
        top ? std::format("ray band: {:.0f} px -> to the edge of the screen (top cascade)", tStart)
            : std::format("ray band: {:.0f} px -> {:.0f} px", tStart, tEnd),
        top ? std::string{ "merges with: nothing (top cascade)" }
            : std::format("merges with: cascade {}, directions {}-{}", n + 1, dir * 4, dir * 4 + 3),
    };
    const i32 boxX{ static_cast<i32>(mouse.x) + 20 };
    const i32 boxY{ static_cast<i32>(mouse.y) + 20 };
    const i32 boxW{ 760 };
    const i32 lineH{ 24 };
    const i32 x{ boxX + boxW > w ? static_cast<i32>(mouse.x) - boxW - 20 : boxX };
    const i32 y{ boxY + lineH * 5 + 10 > h ? static_cast<i32>(mouse.y) - lineH * 5 - 30 : boxY };
    DrawRectangle(x, y, boxW, lineH * 5 + 10, Fade(BLACK, 0.8f));
    for (i32 i{ 0 }; i < 5; ++i)
        DrawText(lines[i].c_str(), x + 8, y + 6 + i * lineH, 20, RAYWHITE);
}

// ---------------------------------------------------------------------------

i32 main()
{
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Radiance Cascades");

    const i32 w{ SCREEN_WIDTH };
    const i32 h{ SCREEN_HEIGHT };

    Shaders shaders{};
    LoadShaders(shaders);

    Paint paint{};
    paint.canvas = LoadRenderTexture(w, h);
    ResetCanvas(paint);

    // 8 bits per channel is plenty for the scene: brightness comes from uEmission.
    RenderTexture2D scene{ LoadRenderTexture(w, h) };
    // Jump Flood stores pixel positions, so it needs full 32-bit floats.
    std::array<RenderTexture2D, 2> jfa{
        LoadRenderTextureEx(w, h, PIXELFORMAT_UNCOMPRESSED_R32G32B32A32),
        LoadRenderTextureEx(w, h, PIXELFORMAT_UNCOMPRESSED_R32G32B32A32),
    };
    std::vector<Cascade> cascades{ CreateCascades(w, h) };
    const i32 cascadeCount{ static_cast<i32>(cascades.size()) };

    f32 emission{ 2.0f };
    i32 view{ 0 };
    constexpr std::array<const char*, 4> viewNames{ "lit scene", "light only", "distance field", "cascade texture" };
    constexpr i32 CASCADE_VIEW{ 3 };
    i32 debugCascade{ 0 };
    bool debugAlpha{ false };

    while (!WindowShouldClose())
    {
        // ---- input ----------------------------------------------------------
        UpdatePaint(paint);
        if (IsKeyPressed(KEY_F5))  LoadShaders(shaders);
        if (IsKeyPressed(KEY_TAB)) view = (view + 1) % static_cast<i32>(viewNames.size());
        if (IsKeyDown(KEY_UP))     emission *= 1.0f + GetFrameTime();
        if (IsKeyDown(KEY_DOWN))   emission /= 1.0f + GetFrameTime();
        if (IsKeyPressed(KEY_LEFT_BRACKET))  debugCascade = std::max(debugCascade - 1, 0);
        if (IsKeyPressed(KEY_RIGHT_BRACKET)) debugCascade = std::min(debugCascade + 1, cascadeCount - 1);
        if (IsKeyPressed(KEY_V))             debugAlpha = !debugAlpha;

        // ---- 1. scene -------------------------------------------------------
        BuildScene(scene, paint);

        // ---- 2. distance field (Jump Flood) ---------------------------------
        RunPass(jfa[0], shaders.seed, [&] {
            SetTex(shaders.seed, "uScene", scene.texture);
        });
        i32 src{ 0 };
        i32 step{ 1 };
        while (step * 2 < std::max(w, h)) step *= 2;
        for (; step >= 1; step /= 2)
        {
            RunPass(jfa[1 - src], shaders.jfa, [&] {
                SetTex(shaders.jfa, "uPrev", jfa[src].texture);
                SetI(shaders.jfa, "uStep", step);
                SetIV2(shaders.jfa, "uSize", w, h);
            });
            src = 1 - src;
        }
        const Texture2D distanceField{ jfa[src].texture };

        // ---- 3. cascades, top to bottom -------------------------------------
        for (i32 n{ cascadeCount - 1 }; n >= 0; --n)
        {
            const Cascade& c{ cascades[n] };
            const bool top{ n == cascadeCount - 1 };
            const Cascade& upper{ top ? c : cascades[n + 1] };
            Shader s{ shaders.cascade };

            RunPass(c.target, s, [&] {
                SetTex(s, "uScene", scene.texture);
                SetTex(s, "uJfa", distanceField);
                // The top cascade has nothing above it; bind something that
                // isn't the target being written to.
                SetTex(s, "uUpper", top ? scene.texture : upper.target.texture);
                SetV2(s, "uResolution", static_cast<f32>(w), static_cast<f32>(h));
                SetI(s, "uCascade", n);
                SetI(s, "uCascadeCount", cascadeCount);
                SetF(s, "uBaseSpacing", BASE_SPACING);
                SetF(s, "uBaseInterval", BASE_INTERVAL);
                SetF(s, "uEmission", emission);
                SetIV2(s, "uTileSize", c.tileW, c.tileH);
                SetIV2(s, "uUpperTileSize", upper.tileW, upper.tileH);
            });
        }

        // ---- 4. composite to screen -----------------------------------------
        BeginDrawing();
        ClearBackground(BLACK);

        Shader s{ shaders.composite };
        BeginShaderMode(s);
        SetTex(s, "uScene", scene.texture);
        SetTex(s, "uJfa", distanceField);
        SetTex(s, "uCascade0", cascades[0].target.texture);
        SetIV2(s, "uTileSize", cascades[0].tileW, cascades[0].tileH);
        SetF(s, "uBaseSpacing", BASE_SPACING);
        SetF(s, "uEmission", emission);
        SetI(s, "uView", view);
        const Texture2D debugTex{ cascades[debugCascade].target.texture };
        SetTex(s, "uDebug", debugTex);
        SetIV2(s, "uDebugSize", debugTex.width, debugTex.height);
        SetV2(s, "uScreenSize", static_cast<f32>(w), static_cast<f32>(h));
        SetI(s, "uDebugAlpha", debugAlpha ? 1 : 0);
        DrawRectangle(0, 0, w, h, WHITE);
        EndShaderMode();

        if (view == CASCADE_VIEW)
        {
            DrawCascadeOverlay(cascades[debugCascade], debugCascade, cascadeCount, w, h);
            DrawText(TextFormat("Cascade %d of %d ([ / ])   Showing: %s (V)", debugCascade, cascadeCount - 1,
                                debugAlpha ? "visibility (alpha): white = free, black = blocked"
                                           : "radiance (rgb)"),
                     10, 85, 20, YELLOW);
        }

        DrawFPS(10, 10);
        DrawText(TextFormat("View: %s (Tab)   Emission: %.2f (Up/Down)   Cascades: %d",
                            viewNames[view], emission, cascadeCount), 10, 35, 20, RAYWHITE);
        DrawText("LMB wall | Shift+LMB erase | RMB light | 1-5 colour | Wheel brush | "
                 "Space mouse light | C clear | R reset | F5 reload shaders",
                 10, 60, 20, RAYWHITE);
        EndDrawing();
    }

    for (Cascade& c : cascades) UnloadRenderTexture(c.target);
    for (RenderTexture2D& t : jfa) UnloadRenderTexture(t);
    UnloadRenderTexture(scene);
    UnloadRenderTexture(paint.canvas);
    UnloadShader(shaders.seed);
    UnloadShader(shaders.jfa);
    UnloadShader(shaders.cascade);
    UnloadShader(shaders.composite);
    CloseWindow();
    return 0;
}
