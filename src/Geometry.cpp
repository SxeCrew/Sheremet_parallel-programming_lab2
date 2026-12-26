#include "Geometry.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

void validateCircle(const Circle & circle)
{
  const auto radius = circle.radius;
  if (radius <= 0) {
    throw std::invalid_argument("Invalid radius");
  }

  const auto minCenter = std::numeric_limits<std::int64_t>::min() + radius;
  const auto maxCenter = std::numeric_limits<std::int64_t>::max() - radius;
  if ((circle.x < minCenter) || (circle.x > maxCenter) || (circle.y < minCenter) || (circle.y > maxCenter)) {
    throw std::out_of_range("Circle frame");
  }
}

Rectangle getFrame(const Circle & circle)
{
  return {circle.x - circle.radius, circle.y - circle.radius, circle.x + circle.radius, circle.y + circle.radius};
}

Rectangle getFrame(const CircleSet & circles)
{
  Rectangle frame = getFrame(circles.at(0));
  for (const auto & circle: circles) {
    const auto bounds = getFrame(circle);
    frame.minX = std::min(frame.minX, bounds.minX);
    frame.minY = std::min(frame.minY, bounds.minY);
    frame.maxX = std::max(frame.maxX, bounds.maxX);
    frame.maxY = std::max(frame.maxY, bounds.maxY);
  }
  return frame;
}
