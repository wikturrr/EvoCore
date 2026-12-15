#include "WorldObject.h"
#include "World.h"
#include <cmath>

constexpr float PI = 3.14159265358979323846f;

WorldObject::~WorldObject() = default;
WorldObject::WorldObject(tp::Vector2D position, float angle) : _pos(position), _angle(angle){}

Perception WorldObject::senseNearest(const World& world, char cls, float sightRadius) const {
    Perception p;
    float minDistSq = sightRadius * sightRadius;
    const WorldObject* closest = nullptr;

    for (const auto& obj : world.getObjects()) {
        if (obj.get() == this || obj->getClass() != cls || !obj->isAlive()) continue;

        float dx = obj->get_position_x() - _pos.x;
        float dy = obj->get_position_y() - _pos.y;
        float distSq = dx * dx + dy * dy;

        if (distSq < minDistSq) {
            minDistSq = distSq;
            closest = obj.get();
        }
    }

    if (closest) {
        float dx = closest->get_position_x() - _pos.x;
        float dy = closest->get_position_y() - _pos.y;
        float deltaAngle = std::atan2(dy, dx) - _angle;

        deltaAngle = std::remainder(deltaAngle, 2.0f * PI); // [-PI, PI]

        p.normalizedDist = std::sqrt(minDistSq) / sightRadius;
        p.normalizedAngle = deltaAngle / PI;
    }

    return p;
}

Senses WorldObject::senseAll(const World& world, float sightRadius) const {
    Senses s;
    s.food      = senseNearest(world, 'F', sightRadius);
    s.herbivore = senseNearest(world, 'H', sightRadius);
    s.predator  = senseNearest(world, 'P', sightRadius);
    return s;
}
