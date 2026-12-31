#include <jni.h>
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

static void writeU16(std::vector<uint8_t>& data, uint16_t value) {
    data.push_back(value & 0xFF);
    data.push_back((value >> 8) & 0xFF);
}

static void writeU32(std::vector<uint8_t>& data, uint32_t value) {
    for (int i = 0; i < 4; i++) {
        data.push_back((value >> (i * 8)) & 0xFF);
    }
}

static std::vector<uint8_t> createSFO() {
    std::vector<uint8_t> data;

    const std::string key = "TITLE";
    const std::string value = "APK2PSP";

    writeU32(data, 0x46535000);
    writeU32(data, 0x00000101);
    writeU32(data, 0x34);
    writeU32(data, 0x3A);
    writeU32(data, 1);

    writeU16(data, 0);
    writeU16(data, 0x0204);
    writeU32(data, value.size() + 1);
    writeU32(data, value.size() + 1);
    writeU32(data, 0);

    for (char c : key) data.push_back(c);
    data.push_back(0);

    for (char c : value) data.push_back(c);
    data.push_back(0);

    return data;
}

extern "C"
JNIEXPORT jboolean JNICALL
Java_com_apk2psp_MainActivity_createEmptyPBP(
    JNIEnv* env,
    jobject,
    jstring outputPath
) {
    const char* path =
        env->GetStringUTFChars(outputPath, nullptr);

    if (path == nullptr) return JNI_FALSE;

    std::vector<uint8_t> sfo = createSFO();

    std::ofstream file(path, std::ios::binary);

    env->ReleaseStringUTFChars(outputPath, path);

    if (!file.is_open()) return JNI_FALSE;

    std::vector<uint8_t> header;

    header.push_back(0);
    header.push_back('P');
    header.push_back('B');
    header.push_back('P');

    writeU32(header, 0x00010000);

    uint32_t start = 40 + sfo.size();

    writeU32(header, 40);

    for (int i = 1; i < 8; i++) {
        writeU32(header, start);
    }

    file.write(
        reinterpret_cast<const char*>(header.data()),
        header.size()
    );

    file.write(
        reinterpret_cast<const char*>(sfo.data()),
        sfo.size()
    );

    file.close();

    return file.good() ? JNI_TRUE : JNI_FALSE;
}
