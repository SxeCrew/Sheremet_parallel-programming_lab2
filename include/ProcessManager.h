#ifndef SYSTEM_PROCESSES_PROCESS_MANAGER_H
#define SYSTEM_PROCESSES_PROCESS_MANAGER_H

#include <map>
#include <string>

#include <sys/types.h>

#include "MonteCarlo.h"

enum class State
{
  Running,
  Completed,
  Failed
};

inline constexpr int invalidFd = -1;

struct Calculation
{
  pid_t pid = 0;
  int readFd = invalidFd;
  State state = State::Failed;
  Result result{};
};

using Calculations = std::map<std::string, Calculation>;

void startCalculation(Calculations & jobs, const std::string & name, const CircleSet & circles,
    const Simulation & simulation);
void updateCalculation(Calculation & job, bool wait);
bool waitForInput(Calculations & jobs);

#endif
