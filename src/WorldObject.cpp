#include "WorldObject.h"

WorldObject::~WorldObject() = default;
WorldObject::WorldObject(tp::Vector2D position, float sight) : _pos(position), _sight(sight){}


