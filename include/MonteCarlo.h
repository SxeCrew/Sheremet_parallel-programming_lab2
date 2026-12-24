#ifndef SYSTEM_PROCESSES_MONTE_CARLO_H
#define SYSTEM_PROCESSES_MONTE_CARLO_H

#include <cstddef>
#include <cstdint>
#include <functional>

#include "Geometry.h"

struct Simulation
{
  std::uint64_t seed;
  std::size_t threads;
  std::uint64_t trials;
};

struct Result
{
  double milliseconds;
  double area;
};

Result runSimulation(const CircleSet & circles, const Simulation & simulation, const std::function<void()> & onStarted);

#endif
