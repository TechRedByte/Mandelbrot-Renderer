#pragma once

#include <utility>
#include <string>

struct Error {
    std::string message;
    explicit Error(std::string text) : message(std::move(text)) {}
};