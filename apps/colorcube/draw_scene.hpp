#pragma once

#include <boost/capy/task.hpp>

#include <libs/corort/executors.hpp>

namespace scene {
class controller;
}

boost::capy::task<void> draw_scene(
    co::io_executor io_exec, co::pool_executor pool_exec, const scene::controller& controller,
    const char* wl_display
);
