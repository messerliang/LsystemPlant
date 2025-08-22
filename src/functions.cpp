#include "functions.h"


std::string utf8_to_ansi(const std::string& utf8_str) {
    // 第一步：UTF-8 转换为 UTF-16（宽字符）
    int wide_len = MultiByteToWideChar(CP_UTF8, 0, utf8_str.c_str(), -1, nullptr, 0);
    if (wide_len == 0) return "";

    std::wstring wide_str(wide_len, 0);
    MultiByteToWideChar(CP_UTF8, 0, utf8_str.c_str(), -1, &wide_str[0], wide_len);

    // 第二步：UTF-16（宽字符） 转 ANSI（GBK 编码）
    int ansi_len = WideCharToMultiByte(CP_ACP, 0, wide_str.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (ansi_len == 0) return "";

    std::string ansi_str(ansi_len, 0);
    WideCharToMultiByte(CP_ACP, 0, wide_str.c_str(), -1, &ansi_str[0], ansi_len, nullptr, nullptr);

    return ansi_str;
}

float uniformFloatDist(float lower, float upper) {
    static std::random_device randomDevice;
    static std::mt19937 gen(randomDevice());

    std::uniform_real_distribution<> floatDist(lower, upper);
    return floatDist(gen);
}

void checkPointer(void* ptr, const char* msg) {
    if (!ptr) {
        std::cout << msg << std::endl;
        exit(-1);
    }

}

uint8_t* opencvLoadImage(const std::string& path, int flip) {
    return nullptr;
}


// 将 aiMatrix4x4 转换为 glm::mat4
glm::mat4 convertToGLMMat4(const aiMatrix4x4& from) {
    glm::mat4 to;

    // Assimp 是按行主序（row-major），GLM 默认也是 row-major（如果不强制列主序）
    to[0][0] = from.a1; to[1][0] = from.a2; to[2][0] = from.a3; to[3][0] = from.a4;
    to[0][1] = from.b1; to[1][1] = from.b2; to[2][1] = from.b3; to[3][1] = from.b4;
    to[0][2] = from.c1; to[1][2] = from.c2; to[2][2] = from.c3; to[3][2] = from.c4;
    to[0][3] = from.d1; to[1][3] = from.d2; to[2][3] = from.d3; to[3][3] = from.d4;

    return to;
}

glm::vec3 convertToGLMVec3(const aiVector3D& v) {
    return glm::vec3(v.x, v.y, v.z);
}

glm::quat convertToGLMQuat(const aiQuaternion& q) {
    // GLM 的构造函数是 glm::quat(w, x, y, z)
    return glm::quat(q.w, q.x, q.y, q.z);
}