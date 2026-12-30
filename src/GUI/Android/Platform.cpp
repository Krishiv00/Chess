#include <algorithm>
#include <cstdint>
#include <thread>

#include <unistd.h>

#include <android/asset_manager.h>
#include <android/native_activity.h>
#include <jni.h>

#include "SFML/System/NativeActivity.hpp"

#include "GUI/Shared/Platform.hpp"
#include "GUI/Android/System.hpp"

namespace {
    // stays attached until the thread ends
    struct Attachment {
        JavaVM* Vm{nullptr};

        ~Attachment() {
            if (Vm) Vm->DetachCurrentThread();
        }
    };

    // one call into MainActivity, frees what it created when it goes out of scope
    class Call final {
    private:
        bool m_Framed{false};

    public:
        JNIEnv* Env{nullptr};
        jobject Activity{nullptr};

        Call() {
            const ANativeActivity* activity = sf::getNativeActivity();
            thread_local Attachment attachment;

            if (activity->vm->GetEnv(reinterpret_cast<void**>(&Env), JNI_VERSION_1_6) != JNI_OK) {
                if (activity->vm->AttachCurrentThread(&Env, nullptr) != JNI_OK) {
                    Env = nullptr;
                    return;
                }

                attachment.Vm = activity->vm;
            }

            Activity = activity->clazz;
            m_Framed = Env->PushLocalFrame(16) == 0;
        }

        ~Call() {
            if (!m_Framed) return;

            // a Java exception left pending would abort the next call
            if (Env->ExceptionCheck()) {
                Env->ExceptionDescribe();
                Env->ExceptionClear();
            }

            Env->PopLocalFrame(nullptr);
        }

        Call(const Call&) = delete;
        Call& operator=(const Call&) = delete;

        [[nodiscard]]
        explicit operator bool() const noexcept {
            return m_Framed;
        }

        [[nodiscard]]
        jmethodID Method(const char* name, const char* signature) const {
            return Env->GetMethodID(Env->GetObjectClass(Activity), name, signature);
        }

        [[nodiscard]]
        jbyteArray Bytes(std::string_view text) const {
            const jsize size = static_cast<jsize>(text.size());
            const jbyteArray array = Env->NewByteArray(size);

            if (array) Env->SetByteArrayRegion(array, 0, size, reinterpret_cast<const jbyte*>(text.data()));

            return array;
        }

        [[nodiscard]]
        std::string String(jbyteArray array) const {
            if (!array) return {};

            std::string text(static_cast<std::size_t>(Env->GetArrayLength(array)), '\0');
            Env->GetByteArrayRegion(array, 0, static_cast<jsize>(text.size()), reinterpret_cast<jbyte*>(text.data()));

            return text;
        }
    };
}

bool Platform::LowPower() noexcept {
    return true;
}

unsigned int Platform::TotalThreads() noexcept {
    return std::max(1u, std::thread::hardware_concurrency());
}

// a phone shares its memory with everything else, an eighth is plenty
unsigned int Platform::MaxHashMB() noexcept {
    const long long bytes = static_cast<long long>(sysconf(_SC_PHYS_PAGES)) * sysconf(_SC_PAGESIZE);

    return static_cast<unsigned int>(std::max(16LL, bytes / (1024 * 1024) / 8));
}

std::filesystem::path Platform::DataPath(std::string_view name) {
    return std::filesystem::path(sf::getNativeActivity()->internalDataPath) / name;
}

// SFML reads relative paths straight from the APK
std::filesystem::path Platform::AssetPath(std::string_view name) {
    return std::filesystem::path(name);
}

std::vector<std::string> Platform::ListAssets(std::string_view directory) {
    std::vector<std::string> names;

    AAssetDir* dir = AAssetManager_openDir(sf::getNativeActivity()->assetManager, std::string(directory).c_str());
    if (!dir) return names;

    while (const char* name = AAssetDir_getNextFileName(dir)) names.emplace_back(name);

    AAssetDir_close(dir);
    std::sort(names.begin(), names.end());

    return names;
}

std::string Platform::ClipboardText() {
    const Call call;
    if (!call) return {};

    return call.String(static_cast<jbyteArray>(call.Env->CallObjectMethod(call.Activity, call.Method("clipboard", "()[B"))));
}

void Platform::SetClipboardText(std::string_view text) {
    const Call call;
    if (!call) return;

    call.Env->CallVoidMethod(call.Activity, call.Method("setClipboard", "([B)V"), call.Bytes(text));
}

void Platform::ShareText(std::string_view text) {
    const Call call;
    if (!call) return;

    call.Env->CallVoidMethod(call.Activity, call.Method("share", "([B)V"), call.Bytes(text));
}

void Android::SetLanVisible(bool visible) {
    const Call call;
    if (!call) return;

    call.Env->CallVoidMethod(call.Activity, call.Method("setLanVisible", "(Z)V"), static_cast<jboolean>(visible));
}

sf::VideoMode Android::WindowMode() {
    return sf::VideoMode::getDesktopMode();
}

void Android::Typed(char32_t) {}

Android::Insets Android::SafeInsets() {
    const Call call;
    if (!call) return {};

    const jintArray array = static_cast<jintArray>(call.Env->CallObjectMethod(call.Activity, call.Method("insets", "()[I")));
    if (!array) return {};

    jint values[4]{};
    call.Env->GetIntArrayRegion(array, 0, 4, values);

    return {values[0], values[1], values[2], values[3]};
}

int Android::KeyboardHeight() {
    const Call call;
    if (!call) return 0;

    return call.Env->CallIntMethod(call.Activity, call.Method("keyboardHeight", "()I"));
}

void Android::OpenTextBox(sf::IntRect area, std::string_view text, std::string_view hint, bool multiline, int maxLength, const TextStyle& style) {
    const Call call;
    if (!call) return;

    // Android wants colors as ARGB
    const auto argb = [](sf::Color c) {
        return static_cast<jint>((std::uint32_t{c.a} << 24) | (std::uint32_t{c.r} << 16) | (std::uint32_t{c.g} << 8) | c.b);
    };
    const jint values[] = {
        style.TextSize, style.PadX, style.PadY, style.Radius, style.Stroke,
        argb(style.Fill), argb(style.Border), argb(style.Text), argb(style.Hint)
    };

    const jintArray look = call.Env->NewIntArray(9);
    if (!look) return;
    call.Env->SetIntArrayRegion(look, 0, 9, values);

    call.Env->CallVoidMethod(
        call.Activity, call.Method("openTextBox", "(IIII[B[BZI[I)V"),
        area.position.x, area.position.y, area.size.x, area.size.y,
        call.Bytes(text), call.Bytes(hint), static_cast<jboolean>(multiline), maxLength, look
    );
}

bool Android::TextBoxShown() {
    const Call call;
    if (!call) return false;

    return call.Env->CallBooleanMethod(call.Activity, call.Method("textBoxShown", "()Z"));
}

void Android::MoveTextBox(sf::IntRect area) {
    const Call call;
    if (!call) return;

    call.Env->CallVoidMethod(
        call.Activity, call.Method("moveTextBox", "(IIII)V"),
        area.position.x, area.position.y, area.size.x, area.size.y
    );
}

std::optional<std::string> Android::TextBoxText() {
    const Call call;
    if (!call) return std::nullopt;

    const jbyteArray array = static_cast<jbyteArray>(call.Env->CallObjectMethod(call.Activity, call.Method("textBoxText", "()[B")));
    if (!array) return std::nullopt;

    return call.String(array);
}

void Android::CloseTextBox() {
    const Call call;
    if (!call) return;

    call.Env->CallVoidMethod(call.Activity, call.Method("closeTextBox", "()V"));
}
