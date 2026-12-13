#include <Common.hpp>
#include <cstring>
#include <raylib.h>
#include <algorithm>
#include <raymath.h>
#include <string>

#include <Math.hpp>

constexpr i32 SCREEN_WIDTH{ 1920 };
constexpr i32 SCREEN_HEIGHT{ 1080 };

struct 
{
    bool collided{ false };
    Vec2 dir;
} g_state;

struct Circle
{
    static constexpr i32 playerRadius{ 30 };
    static constexpr i32 colliderRadius{ 100 };
    static constexpr i32 pointRadius{ 10 };
    static constexpr i32 moveDistancePerSecond{ 500 };

    i32 radius{ playerRadius };
    Color defaultColor{ ORANGE };
    Color collidedColor{ RED };

    
    Vec2 pos;
    Color currentColor{ defaultColor };
    
    void Draw()
    {
        DrawCircle(
            static_cast<i32>(pos.x),
            static_cast<i32>(pos.y),
            radius,
            currentColor
        );
    }

    static 
    bool Collide(const Circle& c1, const Circle& c2)
    {
        auto radiusSum{ c1.radius + c2.radius };
        return Vec2::Distance(c1.pos, c2.pos) < radiusSum;
    }
};

Circle g_player
{
    .pos{SCREEN_WIDTH  / 2.0f, SCREEN_HEIGHT / 4.0f},
};

Circle g_collider
{
    .radius{ Circle::colliderRadius },
    .pos{SCREEN_WIDTH  / 2.0f, SCREEN_HEIGHT * 0.75f},
};

Circle g_collisionPoint
{
    .radius{ Circle::pointRadius },
    .defaultColor{ BLUE },
};
void PollMovementKeysAndSetState()
{
    const f32 currFrameMoveDist{ Circle::moveDistancePerSecond * GetFrameTime() };

    g_state.dir = Vec2{};
    
    if (IsKeyDown(KEY_RIGHT)) 
        ++g_state.dir.x;
    if (IsKeyDown(KEY_LEFT))  
        --g_state.dir.x;
    if (IsKeyDown(KEY_UP))
        --g_state.dir.y;
    if (IsKeyDown(KEY_DOWN))
        ++g_state.dir.y;

    Vec2 moveVec{ g_state.dir.Normalize() * currFrameMoveDist};
    g_player.pos.x = std::clamp(g_player.pos.x + moveVec.x, 0.0f + Circle::playerRadius, static_cast<f32>(SCREEN_WIDTH) - Circle::playerRadius);
    g_player.pos.y = std::clamp(g_player.pos.y + moveVec.y, 0.0f + Circle::playerRadius, static_cast<f32>(SCREEN_HEIGHT) - Circle::playerRadius);

    // mouse player.pos
    // const Vec2 mousePos{ GetMousePosition() };

    // const f32 distance{ Vec2::Distance(mousePos, player.pos) };
    
    // player.currentColor = distance < Circle::radius ? RED : Circle::defaultColor;

    // const std::string text{ std::format("Mouse <-> Circle Distance: {}", distance) };
    // DrawText(text.c_str(), 0, 0, 30, RAYWHITE);
}

static 
void PollChangeFpsKey()
{
    static bool is240{ true }; 
    if (IsKeyPressed(KEY_E)) 
    { 
        if (is240)
        {
            SetTargetFPS(30);
            is240 = false;
        }
        else
        {
            SetTargetFPS(240);
            is240 = true;
        }
    } 
}

i32 main()
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Raylib Window");

    SetTargetFPS(240);
    
    char buffer[17] = "Collision: FALSE";
    buffer[16] = '\0';
    char* boolStart = (buffer + 11);
    while (!WindowShouldClose())
    {
        PollMovementKeysAndSetState();
        PollChangeFpsKey();
        BeginDrawing();
        ClearBackground(GRAY);

        g_player.Draw();
        g_collider.Draw();

        f32 dot{};
        
        if (Circle::Collide(g_player, g_collider))
        {
            const Vec2 dirPlayerCollider{ 
                (g_collider.pos - g_player.pos).Normalize() 
            };

            dot = Vector2DotProduct(
                g_state.dir.ToRaylib(), 
                dirPlayerCollider.ToRaylib()
            );

            if (dot >= 0)
                g_collider.pos += 
                    dirPlayerCollider * (Circle::moveDistancePerSecond  * dot * GetFrameTime());

            g_collider.pos.x = std::clamp(g_collider.pos.x, 0.0f + g_collider.radius, static_cast<f32>(SCREEN_WIDTH) - g_collider.radius);
            g_collider.pos.y = std::clamp(g_collider.pos.y, 0.0f + g_collider.radius, static_cast<f32>(SCREEN_HEIGHT) - g_collider.radius);
            
            // DrawLineEx(
            //     g_collisionPoint.pos.ToRaylib(),
            //     {.x{ 3.0f }, .y{ 400.0f }},
            //     3.0f,
            //     BLUE
            // );

            if (!g_state.collided)
            {
                g_state.collided = true;
                g_player.currentColor  = g_player.collidedColor;
                g_collider.currentColor = g_collider.collidedColor;

                memcpy(boolStart, "TRUE ", std::strlen("TRUE "));  
            }
        }
        else if (g_state.collided)
        {
            g_state.collided = false;
            g_player.currentColor = g_player.defaultColor;
            g_collider.currentColor = g_collider.defaultColor;
            
            memcpy(boolStart, "FALSE", std::strlen("FALSE"));
        }
        
        DrawText(buffer, 0, 0, 30, RAYWHITE);

        auto str = std::format("Dot: {}", dot);
        DrawText(str.c_str(), 0, 35, 30, RAYWHITE);
        
        EndDrawing();
    }

    CloseWindow();

    return 0;
}
