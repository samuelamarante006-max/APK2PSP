#include <jni.h>
#include <string>

extern "C"
JNIEXPORT jstring JNICALL
Java_com_apk2psp_MainActivity_analyzeAPK(
    JNIEnv* env,
    jobject,
    jstring filePath
) {
    const char* path = env->GetStringUTFChars(filePath, nullptr);

    std::string result = "APK2PSP C++ iniciado!\n";
    result += "Arquivo recebido: ";
    result += path;

    env->ReleaseStringUTFChars(filePath, path);

    return env->NewStringUTF(result.c_str());
}
