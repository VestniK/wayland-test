#include "executors_environment.test.hpp"

#include <boost/capy/ex/thread_pool.hpp>

namespace {

constexpr size_t threads_count = 2;

}

std::unique_ptr<executors_environment::environment_data> executors_environment::environment_data_instance;

struct executors_environment::environment_data {
  boost::capy::thread_pool pool{threads_count};
};

void executors_environment::testRunStarting(const Catch::TestRunInfo&) {
  environment_data_instance = std::make_unique<environment_data>();
}

void executors_environment::testRunEnded(const Catch::TestRunStats&) { environment_data_instance.reset(); }

boost::capy::thread_pool::executor_type executors_environment::pool_executor() {
  return environment_data_instance->pool.get_executor();
}

CATCH_REGISTER_LISTENER(executors_environment)
