/**
 * @file  chip_info.cpp
 * @brief chipinfo example
 *
 * @author Kay Donau
 * @date 11.2026
 *
 * @github https://github.com/raspino-org/gpiodWrap
 *
 * gpiodWrap is a part of the Raspino-Project <https://raspino.org>
 * @copyright Copyright (c) 2025-2026 Raspino-Projekt <dev@raspino.org>
 * @license GNU General Public License v3.0 (GPL-3.0-or-later)
 */



#include <iostream>
#include "gpiodWrap.hpp"

gpiodWrap gpio;


int main() {

    std::cout << gpio.getChipInfo() << "\n";

}