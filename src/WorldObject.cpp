#include "WorldObject.h"

WorldObject::~WorldObject() = default;
WorldObject::WorldObject(tp::Vector2D position, float radius): _vec(position), _radius(radius){}


