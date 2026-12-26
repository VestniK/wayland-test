#pragma once

#include <linux/input.h>

#include <span>
#include <string>

#include <boost/corosio/posix_stream_descriptor.hpp>

#include <libs/gamepad/evio_codes.hpp>
#include <libs/gamepad/types/axis.hpp>
#include <libs/sync/sequence.hpp>

namespace evio {

std::expected<input_absinfo, evio::error>
load_absinfo(boost::corosio::posix_stream_descriptor& dev, gamepad::axis axis, gamepad::dimention coord);

input_id load_dev_id(boost::corosio::posix_stream_descriptor& dev);

std::string load_dev_name(boost::corosio::posix_stream_descriptor& dev);

lsync::sequence<std::span<const input_event>> read_events(boost::corosio::posix_stream_descriptor& dev);

} // namespace evio
