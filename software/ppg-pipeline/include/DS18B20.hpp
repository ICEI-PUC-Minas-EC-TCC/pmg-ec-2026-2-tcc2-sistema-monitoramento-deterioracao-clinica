#ifndef DS18B20_HPP
#define DS18B20_HPP

#include <optional>
#include <string>

constexpr const char* DS18B20_W1_DEVICES_DIR = "/sys/bus/w1/devices";

std::optional<double> read_ds18b20_w1_slave(const std::string& w1_slave_path);

std::optional<std::string> find_ds18b20_w1_slave(const std::string& devices_dir = DS18B20_W1_DEVICES_DIR);

std::optional<double> get_temp();

#endif
