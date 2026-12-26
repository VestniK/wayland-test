#pragma once

#include <boost/capy/task.hpp>

#include <libs/corort/executors.hpp>

boost::capy::task<void>
draw_scene(co::io_executor io_exec, co::pool_executor pool_exec, const char* wl_display);
