// Optional, offline build for the English GOG game. No launcher or loader needed.
#include "profile.hpp"
#include "crc32.hpp"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <vector>

namespace {
using namespace pharaoh;
constexpr Word fileSize = 2142208;
constexpr Word fileCrc = 0x17dc5f2e;
constexpr Word textOffset = textVA - imageBase;
static_assert(textOffset + textSize <= fileSize);

bool readFile(const char *name, std::vector<Byte> &data) {
    std::ifstream input(name, std::ios::binary);
    return input.read(reinterpret_cast<char *>(data.data()), fileSize) &&
           input.peek() == std::char_traits<char>::eof() && !input.bad();
}

bool makeHD(std::vector<Byte> &image) {
    // In this release the file offset of .text equals its relative virtual address.
    if (crc32(image.data(), fileSize) != fileCrc ||
        crc32(image.data() + textOffset, textSize) != stockTextCrc)
        return false;
    for (const auto &edit : profile::edits) {
        auto *site = image.data() + (edit.address - imageBase);
        if (crc32(site, edit.length) != edit.originalCrc)
            return false;
        std::copy_n(edit.code, edit.length, site);
    }
    return crc32(image.data() + textOffset, textSize) == profile::correctedTextCrc;
}

int fail(const char *message) {
    std::fprintf(stderr, "%s\n", message);
    return 1;
}
} // namespace

int main() {
    std::vector<Byte> image(fileSize);
    if (!readFile("Pharaoh.exe", image) || !makeHD(image))
        return fail(
            "Expected the original English GOG Pharaoh.exe 2.1.0.0 in this directory.");

    // Exclusive create also refuses an existing output that points to the original.
    constexpr auto output = "PharaohHD.exe";
#ifdef _MSC_VER
    std::FILE *file = nullptr;
    if (::fopen_s(&file, output, "wbx") != 0)
#else
    std::FILE *file = std::fopen(output, "wbx");
    if (!file)
#endif
        return fail("Could not create PharaohHD.exe. Check write access and existing files.");

    const bool written = std::fwrite(image.data(), 1, image.size(), file) == image.size();
    const bool closed = std::fclose(file) == 0;
    std::vector<Byte> check(fileSize);
    if (!written || !closed || !readFile(output, check) || check != image)
        return fail("Could not verify the new PharaohHD.exe. Do not run that copy.");
    std::puts("Created PharaohHD.exe. Choose 1920 x 1080 (Full HD) in the display settings.");
    return 0;
}
