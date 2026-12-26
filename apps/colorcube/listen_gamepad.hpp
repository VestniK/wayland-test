#pragma once

#include <boost/capy/task.hpp>

#include <libs/corort/executors.hpp>

namespace scene {
class controller;
}

boost::capy::task<void> listen_gamepad(co::io_executor io_exec, scene::controller& controller);
