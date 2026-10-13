#pragma once

#include <dlfcn.h>
#include <cstring>
#include <stdexcept>
#include <string>
#include <utility>

class DLLoader {
public:
    explicit DLLoader(const char* path, int flags = RTLD_LAZY | RTLD_LOCAL)
    {
        open(path, flags);
    }

    explicit DLLoader(const std::string& path, int flags = RTLD_LAZY | RTLD_LOCAL)
        : DLLoader(path.c_str(), flags) {}

    DLLoader() = default;

    DLLoader(const DLLoader&) = delete;
    DLLoader& operator=(const DLLoader&) = delete;

    DLLoader(DLLoader&& other) noexcept: handle_(std::exchange(other.handle_, nullptr)),
        path_(std::move(other.path_)) {}

    DLLoader& operator=(DLLoader&& other) noexcept
    {
        if (this != &other) {
            close();
            handle_ = std::exchange(other.handle_, nullptr);
            path_   = std::move(other.path_);
        }

        return *this;
    }

    ~DLLoader() noexcept { close(); }

    void open(const char* path, int flags = RTLD_LAZY | RTLD_LOCAL)
    {
        close();
        ::dlerror();
        handle_ = ::dlopen(path, flags);
        if (!handle_)
            throw std::runtime_error(std::string("DLLoader::open(\"")
                + (path ? path : "<main>") + "\"): " + ::dlerror());
        path_ = path ? path : "";
    }

    void open(const std::string& path, int flags = RTLD_LAZY | RTLD_LOCAL)
    {
        open(path.c_str(), flags);
    }

    void close() noexcept
    {
        if (!handle_)
            return;

        ::dlclose(handle_);
        handle_ = nullptr;
        path_.clear();
    }

    void* sym(const char* name) const
    {
        if (!handle_)
            throw std::runtime_error("DLLoader: no library is open");
        ::dlerror();

        void* ptr = ::dlsym(handle_, name);

        const char* err = ::dlerror();
        if (err)
            throw std::runtime_error(std::string("DLLoader::sym(\"") + name + "\"): " + err);

        return ptr;
    }

    void* sym(const std::string &name) const { return sym(name.c_str()); }

    template<typename T>
    T sym(const char *name) const
    {
        T out{};

        void* raw = sym(name);
        memcpy(&out, &raw, sizeof(out));

        return out;
    }

    template<typename T>
    T sym(const std::string &name) const { return sym<T>(name.c_str()); }

private:
    void *handle_ = nullptr;
    std::string path_;
};
