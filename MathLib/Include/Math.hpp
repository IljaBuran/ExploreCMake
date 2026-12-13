#pragma once
#include "Common.hpp"

#include <cassert>
#include <print>
#include <cmath>

#include <raylib.h>

[[nodiscard]]
u64 Add(u32 a, u32 b) noexcept;

struct Vec2
{
    f32 x{}, y{};

    Vec2() = default;
    
    explicit constexpr 
    Vec2(f32 X, f32 Y) 
        : x(X), y(Y) {}
    
    constexpr 
    Vec2(Vector2 raylibVec)
        : x(raylibVec.x), y(raylibVec.y) {}
        
    constexpr
    Vec2& operator+=(const Vec2& v)
    {
        x += v.x;
        y += v.y;
        return *this;
    }
    
    constexpr
    Vec2& operator-=(const Vec2& v)
    {
        x -= v.x;
        y -= v.y;
        return *this;
    }
    
    constexpr
    Vec2& operator*=(const f32 scalar)
    {
        x *= scalar;
        y *= scalar;
        return *this;
    }

    constexpr
    Vec2& operator/=(const f32 scalar)
    {
        x /= scalar;
        y /= scalar;
        return *this;
    }
    
    constexpr 
    bool operator==(const Vec2& v) const
    {
        return x == v.x && y == v.y;
    }

    constexpr
    bool operator!=(const Vec2& v) const
    {
        return !(*this == v);
    }
    
    constexpr
    friend Vec2 operator+(const Vec2& v1, const Vec2& v2)
    {
        return Vec2{ v1.x + v2.x, v1.y + v2.y };
    }

    constexpr
    friend Vec2 operator-(const Vec2& v1, const Vec2& v2)
    {
        return Vec2{ v1.x - v2.x, v1.y - v2.y };
    }

    constexpr
    friend Vec2 operator-(const Vec2& v)
    {
        return Vec2{ -v.x, -v.y };
    }

    constexpr
    friend Vec2 operator*(const Vec2& v, const f32 scalar) 
    {
        return Vec2{ v.x * scalar, v.y * scalar };
    }
    
    constexpr
    friend Vec2 operator*(const f32 scalar, const Vec2& v)
    {
        return Vec2{ v.x * scalar, v.y * scalar };
    }
    
    constexpr
    friend Vec2 operator/(const Vec2& v, const f32 scalar)
    {
        assert(scalar != 0);
        return Vec2{ v.x / scalar, v.y / scalar };
    }

    constexpr
    Vector2 ToRaylib() const
    {
        return Vector2{ .x = x, .y = y };
    }
    
    void Print() const
    {
        std::print("({}, {})", x, y);
    }

    constexpr
    f32 Length() const
    {
        return std::sqrt(x * x + y * y);
    }
    
    constexpr
    f32 LengthSq() const
    {
        return x * x + y * y;
    }

    constexpr
    Vec2& Normalize()
    {
        const auto l{ Length() };
        if (l > 0.001f)
        {
            x /= l;
            y /= l;
        }
        return *this; 
    }

    constexpr static
    f32 Distance(const Vec2& v1, const Vec2& v2)
    {
        return (v1 - v2).Length();
    }
};

static_assert(Vec2{1.0f, 2.0f} == Vec2{1.0f, 2.0f});
static_assert(Vec2{1.0f, 2.0f} * 2.0f == Vec2{2.0f, 4.0f});
static_assert((6.0f * Vec2{1.0f, 2.0f} - Vec2{3.0f, 6.0f}) / 3.0f  == Vec2{1.0f, 2.0f});

static_assert(Vec2::Distance(Vec2{1.0f, 1.0f}, Vec2{1.0f, 1.0f}) == 0.0f);
