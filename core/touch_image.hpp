#pragma once
#include <cstdint>
#include <vector>
namespace hypermenu {
struct TouchImage {
    int width=0,height=0;
    std::vector<std::uint8_t> pixels;
    explicit operator bool()const{return !pixels.empty();}
};
std::vector<std::uint8_t> encodeIconPng(std::vector<std::uint8_t> const& rgba256);
TouchImage decodeTouchImage(std::vector<std::uint8_t> const& data);
}
