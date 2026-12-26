#include "ProcessManager.h"

#include <cerrno>
#include <cstdlib>
#include <exception>
#include <stdexcept>
#include <vector>

#include <limits.h>
#include <poll.h>
#include <sys/wait.h>
#include <unistd.h>

static_assert(sizeof(Result) <= PIPE_BUF);

static int runChild(int writeFd, const Calculations & jobs, const CircleSet & circles, const Simulation & simulation)
{
  for (const auto & [name, job]: jobs) {
    if (job.state == State::Running) {
      close(job.readFd);
    }
  }

  try {
    const auto confirmStart = [writeFd] {
      const bool started = true;
      if (write(writeFd, &started, sizeof(started)) != sizeof(started)) {
        throw std::runtime_error("Cannot confirm startup");
      }
    };
    const Result result = runSimulation(circles, simulation, confirmStart);
    const auto bytes = write(writeFd, &result, sizeof(result));
    return (bytes == sizeof(result)) ? EXIT_SUCCESS : EXIT_FAILURE;
  } catch (const std::exception &) {
    return EXIT_FAILURE;
  }
}

static bool waitForStart(int readFd)
{
  bool started = false;
  ssize_t bytes = 0;
  do {
    bytes = read(readFd, &started, sizeof(started));
  } while ((bytes < 0) && (errno == EINTR));
  return (bytes == sizeof(started)) && started;
}

static pid_t waitForChild(pid_t pid, bool wait)
{
  const int options = wait ? 0 : WNOHANG;
  pid_t finished = 0;
  do {
    finished = waitpid(pid, nullptr, options);
  } while ((finished < 0) && (errno == EINTR));
  return finished;
}

void startCalculation(Calculations & jobs, const std::string & name, const CircleSet & circles,
    const Simulation & simulation)
{
  if (jobs.contains(name)) {
    throw std::invalid_argument("Duplicate calculation");
  }

  Calculation & job = jobs[name];
  constexpr int pipeEnds = 2;
  int channel[pipeEnds]{};
  if (pipe(channel) < 0) {
    jobs.erase(name);
    throw std::runtime_error("Cannot create pipe");
  }

  const auto [readFd, writeFd] = channel;
  const pid_t pid = fork();
  if (pid < 0) {
    close(readFd);
    close(writeFd);
    jobs.erase(name);
    throw std::runtime_error("Cannot create process");
  }

  if (pid == 0) {
    close(readFd);
    const int code = runChild(writeFd, jobs, circles, simulation);
    close(writeFd);
    _exit(code);
  }

  close(writeFd);
  if (!waitForStart(readFd)) {
    close(readFd);
    waitForChild(pid, true);
    jobs.erase(name);
    throw std::runtime_error("Cannot start calculation");
  }

  job.pid = pid;
  job.readFd = readFd;
  job.state = State::Running;
}

void updateCalculation(Calculation & job, bool wait)
{
  if (job.state != State::Running) {
    return;
  }

  const pid_t finished = waitForChild(job.pid, wait);
  if (finished == 0) {
    return;
  }

  job.state = State::Failed;
  if (finished > 0) {
    const auto bytes = read(job.readFd, &job.result, sizeof(job.result));
    if (bytes == sizeof(job.result)) {
      job.state = State::Completed;
    }
  }
  close(job.readFd);
}

bool waitForInput(Calculations & jobs)
{
  constexpr int waitForever = -1;
  while (true) {
    std::vector<pollfd> inputs{};
    inputs.push_back({STDIN_FILENO, POLLIN, 0});
    for (auto & [name, job]: jobs) {
      updateCalculation(job, false);
      if (job.state == State::Running) {
        inputs.push_back({job.readFd, POLLIN, 0});
      }
    }

    const int ready = poll(inputs.data(), inputs.size(), waitForever);
    if ((ready < 0) && (errno != EINTR)) {
      return false;
    }
    if ((ready > 0) && (inputs.front().revents != 0)) {
      return true;
    }
  }
}
