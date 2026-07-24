#include "WorldObject.h"

WorldObject::~WorldObject() = default;
WorldObject::WorldObject(tp::Vector2D position, float angle) : _pos(position), _angle(angle){}


