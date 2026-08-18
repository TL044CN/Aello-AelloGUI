/**
 * @file ISizer.cpp
 * @author Shodan
 * @brief Base interface for layout algorithms that position a container's children
 * @version 0.1
 * @date 2026-08-18
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "Aello_GUI/Layout/ISizer.hpp"

namespace Aello::GUI {

float ISizer::computeMinMainSize() const {
    return 0.0f;
}

} // namespace Aello::GUI
