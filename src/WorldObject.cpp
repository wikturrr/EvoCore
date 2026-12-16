#include "WorldObject.h"
#include "World.h"
#include <cmath>

constexpr float PI = 3.14159265358979323846f;

WorldObject::~WorldObject() = default;
static unsigned long long nextObjectId = 1;

WorldObject::WorldObject(tp::Vector2D position, float angle) : _pos(position), _angle(angle), _id(nextObjectId++){}

static int classSlot(char cls) {
    switch (cls) {
        case 'F': return 0;
        case 'H': return 1;
        case 'P': return 2;
        default:  return -1;
    }
}

Senses WorldObject::senseAll(const World& world, float sightRadius) const {
    float minDistSq[3];
    const WorldObject* closest[3] = {nullptr, nullptr, nullptr};
    for (float& d : minDistSq) d = sightRadius * sightRadius;

    // jedno przejście po pobliskich komórkach siatki dla wszystkich trzech klas
    world.forEachNear(_pos.x, _pos.y, sightRadius, [&](WorldObject& obj) {
        if (&obj == this || !obj.isAlive()) return;
        int slot = classSlot(obj.getClass());
        if (slot < 0) return;

        float dx = obj.get_position_x() - _pos.x;
        float dy = obj.get_position_y() - _pos.y;
        float distSq = dx * dx + dy * dy;

        if (distSq < minDistSq[slot]) {
            minDistSq[slot] = distSq;
            closest[slot] = &obj;
        }
    });

    auto toPerception = [&](int slot) {
        Perception p;
        if (closest[slot]) {
            float dx = closest[slot]->get_position_x() - _pos.x;
            float dy = closest[slot]->get_position_y() - _pos.y;
            float deltaAngle = std::remainder(std::atan2(dy, dx) - _angle, 2.0f * PI); // [-PI, PI]

            p.normalizedDist = std::sqrt(minDistSq[slot]) / sightRadius;
            p.normalizedAngle = deltaAngle / PI;
        }
        return p;
    };

    Senses s;
    s.food      = toPerception(0);
    s.herbivore = toPerception(1);
    s.predator  = toPerception(2);
    return s;
}
