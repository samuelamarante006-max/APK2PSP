#include <jni.h>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <sys/stat.h>
#include <zlib.h>

static uint16_t read16(const unsigned char* p) {
    return p[0] | (p[1] << 8);
}

static uint32_t read32(const unsigned char* p) {
    return p[0] |
           (p[1] << 8) |
           (p[2] << 16) |
           (p[3] << 24);
}

static bool makeDirectories(const std::string& path) {
    std::string current;

    for (char c : path) {
        current += c;

        if (c == '/') {
            if (!current.empty()) mkdir(current.c_str(), 0777);
        }
    }

    return mkdir(path.c_str(), 0777) == 0 ||
           errno == EEXIST;
}

static bool safeName(const std::string& name) {
    if (name.empty() || name[0] == '/' ||
        name.find('\\') != std::string::npos) {
        return false;
    }

    std::stringstream ss(name);
    std::string part;

    while (std::getline(ss, part, '/')) {
        if (part == "..") return false;
    }

    return true;
}

extern "C"
JNIEXPORT jstring JNICALL
Java_com_apk2psp_MainActivity_extractAPK(
    JNIEnv* env,
    jobject,
    jstring filePath,
    jstring outputPath
) {
    const char* apkPath = env->GetStringUTFChars(filePath, nullptr);
    const char* outPath = env->GetStringUTFChars(outputPath, nullptr);

    if (!apkPath || !outPath) {
        if (apkPath) env->ReleaseStringUTFChars(filePath, apkPath);
        if (outPath) env->ReleaseStringUTFChars(outputPath, outPath);
        return env->NewStringUTF("Erro ao receber os caminhos.");
    }

    std::string apk(apkPath);
    std::string destination(outPath);

    env->ReleaseStringUTFChars(filePath, apkPath);
    env->ReleaseStringUTFChars(outputPath, outPath);

    std::ifstream file(apk, std::ios::binary | std::ios::ate);

    if (!file.is_open()) {
        return env->NewStringUTF("Não foi possível abrir o APK.");
    }

    std::streamsize fileSize = file.tellg();

    if (fileSize < 22) {
        return env->NewStringUTF("APK inválido ou muito pequeno.");
    }

    size_t tailSize = std::min<std::streamsize>(fileSize, 65557);
    std::vector<unsigned char> tail(tailSize);

    file.seekg(fileSize - tailSize);
    file.read(reinterpret_cast<char*>(tail.data()), tailSize);

    int eocd = -1;

    for (int i = static_cast<int>(tailSize) - 22; i >= 0; i--) {
        if (read32(&tail[i]) == 0x06054b50) {
            eocd = i;
            break;
        }
    }

    if (eocd < 0) {
        return env->NewStringUTF("Índice ZIP não encontrado.");
    }

    uint16_t entries = read16(&tail[eocd + 10]);
    uint32_t centralOffset = read32(&tail[eocd + 16]);

    if (!makeDirectories(destination)) {
        return env->NewStringUTF("Não foi possível criar a pasta de saída.");
    }

    file.clear();
    file.seekg(centralOffset);

    int extracted = 0;
    int skipped = 0;
    int failed = 0;

    for (uint32_t i = 0; i < entries; i++) {
        unsigned char header[46];

        file.read(reinterpret_cast<char*>(header), 46);

        if (!file || read32(header) != 0x02014b50) break;

        uint16_t flags = read16(&header[8]);
        uint16_t method = read16(&header[10]);
        uint32_t compressedSize = read32(&header[20]);
        uint32_t uncompressedSize = read32(&header[24]);
        uint16_t nameLength = read16(&header[28]);
        uint16_t extraLength = read16(&header[30]);
        uint16_t commentLength = read16(&header[32]);
        uint32_t localOffset = read32(&header[42]);

        std::string name(nameLength, '\0');
        file.read(&name[0], nameLength);

        if (!file) break;

        file.seekg(extraLength + commentLength, std::ios::cur);

        if (!safeName(name) || (flags & 1) ||
            uncompressedSize > 128 * 1024 * 1024) {
            skipped++;
            continue;
        }

        if (!name.empty() && name.back() == '/') {
            makeDirectories(destination + "/" + name);
            continue;
        }

        if (method != 0 && method != 8) {
            skipped++;
            continue;
        }

        file.clear();
        file.seekg(localOffset);

        unsigned char local[30];
        file.read(reinterpret_cast<char*>(local), 30);

        if (!file || read32(local) != 0x04034b50) {
            failed++;
            file.clear();
            file.seekg(centralOffset);
            continue;
        }

        uint16_t localNameLength = read16(&local[26]);
        uint16_t localExtraLength = read16(&local[28]);

        file.seekg(localNameLength + localExtraLength, std::ios::cur);

        std::vector<unsigned char> compressed(compressedSize);
        file.read(reinterpret_cast<char*>(compressed.data()), compressedSize);

        if (!file) {
            failed++;
            file.clear();
            file.seekg(centralOffset);
            continue;
        }

        std::vector<unsigned char> output(uncompressedSize);

        bool success = false;

        if (method == 0 && compressedSize == uncompressedSize) {
            output = compressed;
            success = true;
        } else if (method == 8) {
            z_stream stream = {};

            stream.next_in = compressed.data();
            stream.avail_in = compressedSize;
            stream.next_out = output.data();
            stream.avail_out = uncompressedSize;

            if (inflateInit2(&stream, -MAX_WBITS) == Z_OK) {
                success = inflate(&stream, Z_FINISH) == Z_STREAM_END &&
                          stream.total_out == uncompressedSize;
                inflateEnd(&stream);
            }
        }

        if (!success) {
            failed++;
            file.clear();
            file.seekg(centralOffset);
            continue;
        }

        std::string fullPath = destination + "/" + name;
        size_t slash = fullPath.find_last_of('/');

        if (slash != std::string::npos) {
            makeDirectories(fullPath.substr(0, slash));
        }

        std::ofstream out(fullPath, std::ios::binary);

        if (out.is_open()) {
            out.write(
                reinterpret_cast<const char*>(output.data()),
                output.size()
            );

            if (out.good()) extracted++;
            else failed++;
        } else {
            failed++;
        }

        file.clear();
        file.seekg(centralOffset);
    }

    std::ostringstream result;

    result << "EXTRAÇÃO CONCLUÍDA\n\n";
    result << "Arquivos extraídos: " << extracted << "\n";
    result << "Arquivos ignorados: " << skipped << "\n";
    result << "Falhas: " << failed << "\n\n";
    result << "Pasta: " << destination;

    return env->NewStringUTF(result.str().c_str());
}
