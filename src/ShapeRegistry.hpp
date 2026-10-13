#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <libconfig.h++>
#include "shapes/IShape.hpp"

class ShapeRegistry {
public:
    ~ShapeRegistry() = default;
    using Factory = std::function<std::shared_ptr<shapes::IShape>(const libconfig::Setting &)>;

    static ShapeRegistry &instance() {
        static ShapeRegistry reg;
        return reg;
    }

    ShapeRegistry(const ShapeRegistry &) = delete;
    ShapeRegistry &operator=(const ShapeRegistry &) = delete;
    ShapeRegistry(ShapeRegistry &&) = delete;
    ShapeRegistry &operator=(ShapeRegistry &&) = delete;

    void registerShape(const std::string &type, Factory factory) {
        factories_[type] = factory;
    }

    void clear() {
        factories_.clear();
    }

    std::shared_ptr<shapes::IShape> create(const std::string &type, const libconfig::Setting &cfg) {
        auto it = factories_.find(type);
        if (it == factories_.end())
            return nullptr;
        return it->second(cfg);
    }

private:
    ShapeRegistry() = default;
    std::unordered_map<std::string, Factory> factories_;
};
