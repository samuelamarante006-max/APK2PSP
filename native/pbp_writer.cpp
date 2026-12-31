#include <jni.h>
#include <cstdint>
#include <fstream>
#include <string>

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

extern "C"
JNIEXPORT jboolean JNICALL
Java_com_apk2psp_MainActivity_createEmptyPBP(
    JNIEnv* env,
    jobject,
    jstring outputPath
) {

    const char* path = env->GetStringUTFChars(
        outputPath,
        nullptr
    );

    PBPWriter writer;

    bool result = writer.create(path);

    env->ReleaseStringUTFChars(
        outputPath,
        path
    );

    return result ? JNI_TRUE : JNI_FALSE;
}
