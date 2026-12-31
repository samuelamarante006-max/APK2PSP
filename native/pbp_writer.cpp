#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

class PBPWriter {
public:

    bool create(const std::string& outputPath) {

        std::ofstream file(
            outputPath,
            std::ios::binary
        );

        if (!file.is_open()) {
            return false;
        }

        const uint32_t magic = 0x5053507E;
        const uint32_t version = 0x00010000;

        uint32_t offsets[8];

        for (int i = 0; i < 8; i++) {
            offsets[i] = 40;
        }

        file.write(
            reinterpret_cast<const char*>(&magic),
            sizeof(magic)
        );

        file.write(
            reinterpret_cast<const char*>(&version),
            sizeof(version)
        );

        file.write(
            reinterpret_cast<const char*>(offsets),
            sizeof(offsets)
        );

        file.close();

        return true;
    }
};
