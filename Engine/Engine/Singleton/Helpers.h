#pragma once
#include <SFML/System/Vector2.hpp>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <SFML/Graphics/Rect.hpp>

namespace diji
{
    enum class Directions
    {
        None = 0,
        Left = 1,
        Right = 2,
        Up = 3,
        Down = 4
    };
    
    class Helpers final
    {
    public:
        static constexpr double PI = std::numbers::pi;
        static constexpr double EPSILON = 1e-6f;

        // todo: rename isFloatZero
        static bool isZero(const float value)
        {
            return std::fabs(value) < EPSILON;
        }

        static bool AreVectorsEqual(const sf::Vector2f& a, const sf::Vector2f& b)
        {
            return AreFloatEqual(a.x, b.x) && AreFloatEqual(a.y, b.y);
        }

        static bool AreFloatEqual(const float a, const float b)
        {
            return std::fabs(a - b) < EPSILON;
        }

        static sf::Vector2f Normalize(const sf::Vector2f& v)
        {
            const float length = std::sqrt(v.x * v.x + v.y * v.y);
            if (isZero(length)) return sf::Vector2f{0.f, 0.f};
            return sf::Vector2f{v.x / length, v.y / length};
        }

        template<typename T>
        static sf::Vector2<T> DirectionToVector(const Directions direction)
        {
            static_assert(std::is_signed_v<T>, "Direction vectors need a signed component type.");

            switch (direction)
            {
            case Directions::Left:
                return sf::Vector2<T>{ static_cast<T>(-1), static_cast<T>(0) };
            case Directions::Right:
                return sf::Vector2<T>{ static_cast<T>(1), static_cast<T>(0) };
            case Directions::Up:
                return sf::Vector2<T>{ static_cast<T>(0), static_cast<T>(-1) };
            case Directions::Down:
                return sf::Vector2<T>{ static_cast<T>(0), static_cast<T>(1) };
            case Directions::None:
                break;
            }

            return sf::Vector2<T>{};
        }

        template<typename T>
        static Directions VectorToDirection(const sf::Vector2<T>& vector)
        {
            if (vector.x > static_cast<T>(0))
                return Directions::Right;
            if (vector.x < static_cast<T>(0))
                return Directions::Left;
            if (vector.y < static_cast<T>(0))
                return Directions::Up;
            if (vector.y > static_cast<T>(0))
                return Directions::Down;

            return Directions::None;
        }

        static Directions GetOppositeDirection(const Directions direction)
        {
            switch (direction)
            {
            case Directions::Left:
                return Directions::Right;
            case Directions::Right:
                return Directions::Left;
            case Directions::Up:
                return Directions::Down;
            case Directions::Down:
                return Directions::Up;
            case Directions::None:
                break;
            }

            return Directions::None;
        }

        static Directions StringToDirection(const std::string& direction)
        {
            if (direction == "Left")
                return Directions::Left;
            if (direction == "Right")
                return Directions::Right;
            if (direction == "Up")
                return Directions::Up;
            if (direction == "Down")
                return Directions::Down;

            throw std::runtime_error("Invalid direction: " + direction);
        }

        static std::string DirectionToString(const Directions direction)
        {
            switch (direction)
            {
            case Directions::Left:
                return "Left";
            case Directions::Right:
                return "Right";
            case Directions::Up:
                return "Up";
            case Directions::Down:
                return "Down";
            case Directions::None:
                break;
            }

            throw std::runtime_error("Cannot convert Directions::None to a string.");
        }

        template<typename T>
        static T lerp(const T& a, const T& b, float alpha)
        {
            alpha = clamp01(alpha);
            return a + (b - a) * alpha;
        }

        static sf::Vector2f lerp(const sf::Vector2f& a, const sf::Vector2f& b, float alpha)
        {
            alpha = clamp01(alpha);
            return { lerp(a.x, b.x, alpha), lerp(a.y, b.y, alpha) };
        }

        static float DotProduct(const sf::Vector2f& a, const sf::Vector2f& b)
        {
            return a.x * b.x + a.y * b.y;
        }

        static float Distance(const sf::Vector2f& a, const sf::Vector2f& b)
        {
            const float dx = b.x - a.x;
            const float dy = b.y - a.y;
            return std::sqrt(dx * dx + dy * dy);
        }

        static float DistanceSquared(const sf::Vector2f& a, const sf::Vector2f& b)
        {
            const float dx = b.x - a.x;
            const float dy = b.y - a.y;
            return dx * dx + dy * dy;
        }

        template <typename T>
        static T Length(const sf::Vector2<T>& v)
        {
            return static_cast<T>(std::hypot(static_cast<double>(v.x), static_cast<double>(v.y)));
        }

        static float LengthFast(const sf::Vector2f& v)
        {
            return std::sqrt(v.x * v.x + v.y * v.y);
        }

        static float LengthSquared(const sf::Vector2f& v)
        {
            return v.x * v.x + v.y * v.y;
        }
        
        template<typename T>
        constexpr T DegToRad(T degrees) noexcept
        {
            static_assert(std::is_floating_point_v<T>, "DegToRad requires a floating point type");
            return degrees * static_cast<T>(PI / 180.0);
        }

        template<typename T>
        constexpr T RadToDeg(T radians) noexcept
        {
            static_assert(std::is_floating_point_v<T>, "RadToDeg requires a floating point type");
            return radians * static_cast<T>(180.0 / PI);
        }

        // Convenience overloads for common types
        constexpr float DegToRadF(const float d) noexcept { return DegToRad<float>(d); }
        constexpr double DegToRadD(const double d) noexcept { return DegToRad<double>(d); }

        constexpr float RadToDegF(const float r) noexcept { return RadToDeg<float>(r); }
        constexpr double RadToDegD(const double r) noexcept { return RadToDeg<double>(r); }

        static float clamp01(const float v)
        {
            return v < 0.f ? 0.f : v > 1.f ? 1.f : v;
        }

        static bool RectsOverlap(const sf::FloatRect& a, const sf::FloatRect& b)
        {
            return (a.position.x < b.position.x + b.size.x) &&
                   (a.position.x + a.size.x > b.position.x) &&
                   (a.position.y < b.position.y + b.size.y) &&
                   (a.position.y + a.size.y > b.position.y);
        }

    };
}
