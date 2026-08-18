/**
 * @file PopupWindow.cpp
 * @author Shodan
 * @brief Base for a class that owns one whole GUILayer around a single root
 * widget
 * @version 0.1
 * @date 2026-08-18
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "Aello_GUI/Core/PopupWindow.hpp"

namespace Aello::GUI {

PopupWindow::PopupWindow(uint32_t width, uint32_t height, std::shared_ptr<IFontAsset> font)
    : mGuiLayer(std::make_unique<GUILayer>(width, height, font)), mFont(std::move(font)) {}

IWidget* PopupWindow::setRoot(std::unique_ptr<IWidget> root) {
    mRoot = mGuiLayer->addWidget(std::move(root));
    return mRoot;
}

IWidget* PopupWindow::getRoot() const {
    return mRoot;
}

std::unique_ptr<GUILayer> PopupWindow::releaseLayer() {
    return std::move(mGuiLayer);
}

} // namespace Aello::GUI
