#include <iostream>
#include <string>

class APKReader {
public:
    bool open(const std::string& path) {
        std::cout << "APK selecionado: " << path << std::endl;
        return true;
    }

    void analyze() {
        std::cout << "Analisador APK2PSP iniciado." << std::endl;
    }
};
