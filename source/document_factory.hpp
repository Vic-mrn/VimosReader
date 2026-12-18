#pragma once

#include "document.hpp"

#include <memory>
#include <string>

namespace vimo {

std::unique_ptr<IDocument> openDocument(const std::string& path, bool lowMemoryMode, std::string& outError);
bool saveRenderedPagePng(const RenderedPage& page, const std::string& pngPath);
std::string hashPathHex(const std::string& path);

} // namespace vimo
