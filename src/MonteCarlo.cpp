#include "MonteCarlo.h"

#include <chrono>
#include <functional>
#include <random>
#include <stop_token>
#include <thread>
#include <vector>

struct LocalCircle
{
  double x;
  double y;
  double radius;
};

struct SamplingArea
{
  double width;
  double height;
  std::vector<LocalCircle> circles;
};

static double getOffset(std::int64_t value, std::int64_t origin)
{
  if ((origin < 0) && (value >= 0)) {
    return static_cast<double>(value) - static_cast<double>(origin);
  }
  return static_cast<double>(value - origin);
}

static SamplingArea prepareArea(const CircleSet & circles)
{
  const auto frame = getFrame(circles);
  SamplingArea area{};
  area.width = getOffset(frame.maxX, frame.minX);
  area.height = getOffset(frame.maxY, frame.minY);
  for (const auto & circle: circles) {
    const double x = getOffset(circle.x, frame.minX);
    const double y = getOffset(circle.y, frame.minY);
    area.circles.push_back({x, y, static_cast<double>(circle.radius)});
  }
  return area;
}

static void countHits(std::stop_token stop, const SamplingArea & area, std::uint64_t trials,
    std::uint64_t seed, std::uint64_t & result)
{
  std::mt19937_64 generator(seed);
  std::uniform_real_distribution<double> sampleX(0, area.width);
  std::uniform_real_distribution<double> sampleY(0, area.height);
  std::uint64_t hits = 0;

  for (std::uint64_t i = 0; i < trials; ++i) {
    if (stop.stop_requested()) {
      return;
    }
    const double x = sampleX(generator);
    const double y = sampleY(generator);

    for (const auto & circle: area.circles) {
      const double dx = x - circle.x;
      const double dy = y - circle.y;
      if ((dx * dx + dy * dy) <= circle.radius * circle.radius) {
        ++hits;
        break;
      }
    }
  }
  result = hits;
}

Result runSimulation(const CircleSet & circles, const Simulation & simulation, const std::function<void()> & onStarted)
{
  const auto start = std::chrono::steady_clock::now();
  const auto area = prepareArea(circles);
  const auto trialsPerThread = simulation.trials / simulation.threads;
  const auto remainder = simulation.trials % simulation.threads;
  std::vector<std::uint64_t> hits(simulation.threads);
  std::vector<std::jthread> workers{};
  workers.reserve(simulation.threads);

  for (std::size_t i = 0; i < simulation.threads; ++i) {
    auto share = trialsPerThread;
    if (i < remainder) {
      ++share;
    }

    const auto seed = simulation.seed + i;
    workers.emplace_back(countHits, std::cref(area), share, seed, std::ref(hits[i]));
  }

  onStarted();
  for (auto & worker: workers) {
    worker.join();
  }

  std::uint64_t totalHits = 0;
  for (const auto threadHits: hits) {
    totalHits += threadHits;
  }

  const double fraction = static_cast<double>(totalHits) / static_cast<double>(simulation.trials);
  const double coveredArea = area.width * area.height * fraction;
  const auto finish = std::chrono::steady_clock::now();
  const std::chrono::duration<double, std::milli> elapsed = finish - start;
  return {elapsed.count(), coveredArea};
}
