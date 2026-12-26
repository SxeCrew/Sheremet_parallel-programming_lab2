#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>

#include "Geometry.h"
#include "ProcessManager.h"

constexpr char invalidCommandMessage[] = "<INVALID COMMAND>\n";

struct Program
{
  std::map<std::string, Circle> circles;
  std::map<std::string, CircleSet> sets;
  Calculations calculations;
};

static void checkName(const std::string & name)
{
  if (name.empty() || !std::isalpha(static_cast<unsigned char>(name.front()))) {
    throw std::invalid_argument("Invalid name");
  }
}

static void checkEnd(std::istream & input)
{
  std::string extra{};
  if (input >> extra) {
    throw std::invalid_argument("Too many arguments");
  }
}

static std::int64_t readInteger(std::istream & input)
{
  std::string word{};
  input >> word;
  std::size_t end = 0;
  const auto value = std::stoll(word, &end);
  if (end != word.size()) {
    throw std::invalid_argument("Invalid integer");
  }
  return value;
}

static std::uint64_t readUnsigned(std::istream & input)
{
  std::string word{};
  if (!(input >> word) || (word.front() == '-')) {
    throw std::invalid_argument("Expected unsigned integer");
  }
  std::size_t end = 0;
  const auto value = std::stoull(word, &end);
  if (end != word.size()) {
    throw std::invalid_argument("Invalid count");
  }
  return value;
}

static void printCircle(const Circle & circle)
{
  std::cout << circle.radius << " (" << circle.x << ' ' << circle.y << ")\n";
}

static void printFrame(const Rectangle & frame)
{
  std::cout << '(' << frame.minX << ' ' << frame.minY << ") (" << frame.maxX << ' ' << frame.maxY << ")\n";
}

static void createCircle(Program & program, const std::string & name, std::istream & input)
{
  checkName(name);
  if (program.circles.contains(name)) {
    throw std::invalid_argument("Duplicate circle");
  }

  Circle circle{};
  circle.radius = readInteger(input);
  circle.x = readInteger(input);
  circle.y = readInteger(input);
  checkEnd(input);
  validateCircle(circle);
  program.circles[name] = circle;
}

static void createSet(Program & program, const std::string & name, std::istream & input)
{
  checkName(name);
  if (program.sets.contains(name)) {
    throw std::invalid_argument("Duplicate set");
  }

  const auto size = readUnsigned(input);
  CircleSet circles{};
  std::string circleName{};
  while (input >> circleName) {
    circles.push_back(program.circles.at(circleName));
  }
  if ((size == 0) || (circles.size() != size)) {
    throw std::invalid_argument("Wrong set size");
  }
  program.sets[name] = circles;
}

static void startArea(Program & program, const std::string & name, std::istream & input)
{
  checkName(name);
  const auto seed = readUnsigned(input);
  std::string setName{};
  input >> setName;
  const auto threads = readUnsigned(input);
  const auto trials = readUnsigned(input);
  checkEnd(input);

  if ((threads == 0) || (trials == 0) || (threads > std::numeric_limits<std::size_t>::max())) {
    throw std::invalid_argument("Invalid simulation size");
  }
  const Simulation simulation{seed, static_cast<std::size_t>(threads), trials};
  startCalculation(program.calculations, name, program.sets.at(setName), simulation);
}

static void printResult(const std::string & name, const Calculation & calculation)
{
  if (calculation.state == State::Running) {
    std::cout << name << " <IN PROGRESS>\n";
  } else if (calculation.state == State::Failed) {
    std::cout << invalidCommandMessage;
  } else {
    const auto & result = calculation.result;
    std::cout << name << ' ' << result.milliseconds << ' ' << result.area << '\n';
  }
}

static void executeCommand(Program & program, const std::string & line)
{
  constexpr char waitCommand[] = "wait";
  std::istringstream input(line);
  std::string command{};
  if (!(input >> command)) {
    return;
  }

  std::string name{};
  input >> name;
  if (command == "circle") {
    createCircle(program, name, input);
  } else if (command == "set") {
    createSet(program, name, input);
  } else if (command == "area-on") {
    startArea(program, name, input);
  } else if (command == "show") {
    checkEnd(input);
    printCircle(program.circles.at(name));
  } else if (command == "showset") {
    checkEnd(input);
    for (const auto & circle: program.sets.at(name)) {
      printCircle(circle);
    }
  } else if (command == "frame") {
    checkEnd(input);
    printFrame(getFrame(program.circles.at(name)));
  } else if (command == "frameset") {
    checkEnd(input);
    printFrame(getFrame(program.sets.at(name)));
  } else if ((command == "status") || (command == waitCommand)) {
    checkEnd(input);
    auto & calculation = program.calculations.at(name);
    const bool wait = (command == waitCommand);
    updateCalculation(calculation, wait);
    printResult(name, calculation);
  } else {
    std::cout << "<UNKNOWN COMMAND>\n";
  }
}

int main()
{
  constexpr int decimalPlaces = 3;
  std::cout << std::fixed << std::setprecision(decimalPlaces);

  std::setbuf(stdin, nullptr);
  Program program{};
  std::string line{};
  while (waitForInput(program.calculations) && std::getline(std::cin, line)) {
    try {
      executeCommand(program, line);
    } catch (const std::exception &) {
      std::cout << invalidCommandMessage;
    }
    std::cout.flush();
  }

  for (auto & [name, job]: program.calculations) {
    updateCalculation(job, true);
  }
  return EXIT_SUCCESS;
}
