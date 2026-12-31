#include <jni.h>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>

static uint16_t read16(const unsigned char* p) {
    return p[0] | (p[1] << 8);
}

static uint32_t read32(const unsigned char* p) {
    return p[0] |
           (p[1] << 8) |
           (p[2] << 16) |
           (p[3] << 24);
}

extern "C"
JNIEXPORT jstring JNICALL
Java_com_apk2psp_MainActivity_analyzeAPK(
    JNIEnv* env,
    jobject,
    jstring filePath
) {
    const char* path = env->GetStringUTFChars(filePath, nullptr);

    if (!path) {
        return env->NewStringUTF("Erro ao receber o caminho.");
    }

    std::ifstream file(path, std::ios::binary | std::ios::ate);
    env->ReleaseStringUTFChars(filePath, path);

    if (!file.is_open()) {
        return env->NewStringUTF("Não foi possível abrir o APK.");
    }

    std::streamsize fileSize = file.tellg();

    if (fileSize < 22) {
        return env->NewStringUTF("Arquivo muito pequeno para ser um APK válido.");
    }

    size_t tailSize = static_cast<size_t>(
        std::min<std::streamsize>(fileSize, 65557)
    );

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
        return env->NewStringUTF("Estrutura ZIP não encontrada no APK.");
    }

    uint16_t totalEntries = read16(&tail[eocd + 10]);
    uint32_t centralOffset = read32(&tail[eocd + 16]);

    file.clear();
    file.seekg(centralOffset);

    int assets = 0;
    int libraries = 0;
    int images = 0;
    int sounds = 0;
    int otherFiles = 0;

    std::vector<std::string> importantFiles;

    for (uint32_t i = 0; i < totalEntries; i++) {
        unsigned char header[46];

        file.read(reinterpret_cast<char*>(header), 46);

        if (!file || read32(header) != 0x02014b50) {
            break;
        }

        uint32_t uncompressedSize = read32(&header[24]);
        uint16_t nameLength = read16(&header[28]);
        uint16_t extraLength = read16(&header[30]);
        uint16_t commentLength = read16(&header[32]);

        std::string name(nameLength, '\0');

        file.read(&name[0], nameLength);

        if (!file) break;

        file.seekg(extraLength + commentLength, std::ios::cur);

        std::string lower = name;

        std::transform(
            lower.begin(),
            lower.end(),
            lower.begin(),
            [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            }
        );

        if (lower.find("assets/") == 0) {
            assets++;
        } else if (lower.find("lib/") == 0) {
            libraries++;
        } else {
            otherFiles++;
        }

        if (lower.find(".png") != std::string::npos ||
            lower.find(".jpg") != std::string::npos ||
            lower.find(".webp") != std::string::npos) {
            images++;
        }

        if (lower.find(".ogg") != std::string::npos ||
            lower.find(".mp3") != std::string::npos ||
            lower.find(".wav") != std::string::npos ||
            lower.find(".m4a") != std::string::npos) {
            sounds++;
        }

        if (importantFiles.size() < 25) {
            importantFiles.push_back(name);
        }
    }

    std::ostringstream result;

    result << "ANÁLISE DO APK CONCLUÍDA\n\n";

    result << "Tamanho: "
           << (fileSize / 1024)
           << " KB\n";

    result << "Arquivos ZIP: "
           << totalEntries << "\n";

    result << "Arquivos em assets: "
           << assets << "\n";

    result << "Bibliotecas: "
           << libraries << "\n";

    result << "Outros arquivos: "
           << otherFiles << "\n";

    result << "Imagens identificadas: "
           << images << "\n";

    result << "Áudios identificados: "
           << sounds << "\n\n";

    result << "PRIMEIROS ARQUIVOS ENCONTRADOS:\n";

    for (const auto& name : importantFiles) {
        result << "- " << name << "\n";
    }

    result << "\nAnálise inicial realizada em C++.";

    return env->NewStringUTF(result.str().c_str());
}
