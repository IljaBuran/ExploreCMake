#include <Common.hpp>
#include <raylib.h>
#include <algorithm>

constexpr i32 SCREEN_WIDTH = 1920;
constexpr i32 SCREEN_HEIGHT = 1080;

struct Task1
{
    // 1. Draw a circle in the center of the screen. Its position is two floats, x and y.
    static
    void Draw()
    {
        constexpr i32   radius    = 100;
        constexpr Color color     = ORANGE;
        
        DrawCircle(
            static_cast<i32>(positionX),
            static_cast<i32>(positionY),
            radius,
            color
        );
    }

    // 2. Move it with the arrow keys (IsKeyDown(KEY_RIGHT) and so on) by 4 pixels per frame.
    static 
    void PollMovementKeys()
    {
        constexpr i32 moveFactor = 400; 
        const f32 currentFrameFactor{ moveFactor * GetFrameTime() };
        if (IsKeyDown(KEY_RIGHT)) 
        { 
            positionX += currentFrameFactor;
            positionX = std::clamp(positionX, 0.0f, static_cast<f32>(SCREEN_WIDTH));
        } 
        if (IsKeyDown(KEY_LEFT))  
        {
            positionX -= currentFrameFactor; 
            positionX = std::clamp(positionX, 0.0f, static_cast<f32>(SCREEN_WIDTH));
        } 
        if (IsKeyDown(KEY_UP))    
        {
            positionY -= currentFrameFactor; 
            positionY = std::clamp(positionY, 0.0f, static_cast<f32>(SCREEN_HEIGHT));
        } 
        if (IsKeyDown(KEY_DOWN))  
        {
            positionY += currentFrameFactor; 
            positionY = std::clamp(positionY, 0.0f, static_cast<f32>(SCREEN_HEIGHT));
        } 
    }
    
    // 3. Change SetTargetFPS(60) to 30. The circle now moves at half the speed. Fix this with delta time: speed is in pixels per second, and each frame you do x += speed * GetFrameTime().
    static 
    void PollChangeFpsKey()
    {
        static bool is240 = true; 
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

     static inline f32 positionX = SCREEN_WIDTH  / 2.0f;
     static inline f32 positionY = SCREEN_HEIGHT / 2.0f;
};

// Create struct Vec2 { f32 x, y; }; in MathLib. Give it +, -, multiplication by a number, and a ToRaylib() helper that converts it to raylib's Vector2. Rewrite Level 1 to use it.
// - Concept: a vector is a pair of numbers. The same type can mean a point (where something is) or a direction plus amount (how far it moves). Point + vector = point. Point − point = vector.
struct Task2
{
    struct Vec2
    {
        f32 x{}, y{};

        Vec2& operator+=(const Vec2& v)
        {
            x += v.x;
            y += v.y;
            return *this;
        }
        
        Vec2& operator-=(const Vec2& v)
        {
            x -= v.x;
            y -= v.y;
            return *this;
        }
        
        Vec2& operator*=(const f32 scalar)
        {
            x *= scalar;
            y *= scalar;
            return *this;
        }

        Vec2& operator/=(const f32 scalar)
        {
            x /= scalar;
            y /= scalar;
            return *this;
        }
        
        friend Vec2 operator+(const Vec2& v1, const Vec2& v2)
        {
            return Vec2{ v1.x + v2.x, v1.y + v2.y };
        }
        
        friend Vec2 operator-(const Vec2& v1, const Vec2& v2)
        {
            return Vec2{ v1.x - v2.x, v1.y - v2.y };
        }
    };
};

i32 main()
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Raylib Window");

    SetTargetFPS(240);
    
    while (!WindowShouldClose())
    {
        Task1::PollMovementKeys();
        Task1::PollChangeFpsKey();
        BeginDrawing();
        {
            ClearBackground(RAYWHITE);

            Task1::Draw();
        }
        EndDrawing();
    }

    CloseWindow();

    return 0;
}
