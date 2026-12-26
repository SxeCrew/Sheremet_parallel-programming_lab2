#ifndef SYSTEM_PROCESSES_GEOMETRY_H
#define SYSTEM_PROCESSES_GEOMETRY_H

#include <cstdint>
#include <vector>

struct Circle
{
  std::int64_t radius;
  std::int64_t x;
  std::int64_t y;
};

using CircleSet = std::vector<Circle>;

struct Rectangle
{
  std::int64_t minX;
  std::int64_t minY;
  std::int64_t maxX;
  std::int64_t maxY;
};

void validateCircle(const Circle & circle);
Rectangle getFrame(const Circle & circle);
Rectangle getFrame(const CircleSet & circles);

#endif
