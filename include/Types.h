#pragma once
#include<math.h>

namespace tp{
    struct Vector2D{
        float x = 0; float y = 0;

        Vector2D(float p_x, float p_y) : x(p_x), y(p_y){}
        Vector2D() = default;

        Vector2D& operator+=(const Vector2D& other){
            x += other.x;
            y += other.y;
            return *this;
        }
        Vector2D& operator-=(const Vector2D& other){
            x -= other.x;
            y -= other.y;
            return *this;
        }
        Vector2D& operator*=(float a){
            x *= a;
            y *= a;
            return *this;
        }
        Vector2D operator+(const Vector2D& other){
            return Vector2D(x+other.x, y+ other.y);
        }
        Vector2D operator-(const Vector2D& other){
            return Vector2D(x+other.x, y+ other.y);
        }
        Vector2D operator*(float a){
            return Vector2D(x*a, y*a);
        }
        float length() const{
            return sqrt((x*x)+(y*y));
        }
        Vector2D normalize() const{
            float len = length();
            if(len != 0)
                return Vector2D(x/len, y/len);
            return Vector2D(0,0);
        }
        float distance(const Vector2D& other){
            return sqrt(pow(x-other.x,2)+ pow(y-other.y,2));
        }
    };
}

struct Senses {
    float normalizedDist = 1.0f;  // [0..1] - 0: tuż obok, 1: na krawędzi lub brak
    float normalizedAngle = 0.0f; // [-1..1] - -1: w lewo, 0: prosto, 1: w prawo
};