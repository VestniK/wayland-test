#pragma once

#include <boost/capy/ex/thread_pool.hpp>
#include <boost/corosio/io_context.hpp>

namespace co {

using pool_executor = boost::capy::thread_pool::executor_type;
using io_executor = boost::corosio::io_context::executor_type;

} // namespace co
