#include <exception>
#include <iostream>
#include <stdexcept>
#include "Scene.hpp"
#include "Vector.hpp"
#include "commons.hpp"
#include <libconfig.h++>

static void display_help()
{
    std::cout << "\nusage: ./raytracer [options] SCENE_FILE\n\n"
    << " -h\t\t display this help message\n"
    << " -b\t\t enable SFML gui\n"
    << " -t N\t\t run with N threads\n"
    << " -r N\t\t run with N rebounds per hit\n"
    << " -o STRING\t write render to STRING file in ppm format\n"
    << " -s STRING N\t apply shader STRING with N intensity\n"
    << std::endl;
}

// TODO: check for the list of shaders under plugins/
static void display_shaders()
{
    std::cout << "\nList of shaders\n\n"
    << " name\t\trange\trecommended\n"
    << " blur\t\t1-*\t~5\n"
    << " mexican\t1-100\t100\n"
    << " trianglepp\t1-100\t~25"
    << std::endl;
}

static void parse_args(int argc, char **argv, raytracer::Scene &scene)
{
    for (int i = 1; i < argc; i++) {
        const std::string arg = argv[i];

        if (arg == "-t") {
            if (++i >= argc)
                throw std::runtime_error("Missing argument for -t");
            scene.threads_ = std::max(1, std::stoi(argv[i]));
        } else if (arg == "-s") {
            if (i + 2 >= argc) {
                display_shaders();
                throw std::runtime_error("Missing arguments for -s");
            }
            scene.addShader(argv[i + 1], std::stoi(argv[i + 2]));
            i += 2;
        } else if (arg == "-o") {
            if (++i >= argc)
                throw std::runtime_error("Missing argument for -o");
            scene.output_file_ = argv[i];
        } else if (arg == "-b") {
            scene.gui_ = true;
        } else if (arg == "-r") {
            if (++i >= argc)
                throw std::runtime_error("Missing argument for -r");
            scene.rebounds_ = std::max(1, std::stoi(argv[i]));
        } else if (arg == "-h") {
            display_help();
            exit(0);
        } else {
            scene.config_file_ = arg;
        }
    }
}
void parse_file(std::string &path, raytracer::Scene &scene)
{
    libconfig::Config cfg;
    try {
        cfg.readFile(path.c_str());
    } catch (const libconfig::FileIOException &) {
        std::cerr << "[ERROR]: " << path << ": I/O error while reading file." << std::endl;
        exit(84);
    } catch (const libconfig::ParseException &pex) {
        std::cerr << "[ERROR]: Parse error at " << pex.getFile() << ":" << pex.getLine()
                  << " - " << pex.getError() << std::endl;
        exit(84);
    }

    const libconfig::Setting &root = cfg.getRoot();

    if (root.exists("imports")) {
        const libconfig::Setting &imports = root["imports"];
        for (int i = 0; i < imports.getLength(); ++i) {
            std::string import_path = imports[i];
            parse_file(import_path, scene);
        }
    }

    if (root.exists("camera")) {
        try {
            const libconfig::Setting &camera = root["camera"];

            scene.camera_.lookfrom_ = parsePosition(camera["position"]);

            scene.camera_.lookat_ = parsePosition(camera["rotation"]);

            const libconfig::Setting &resolution = camera["resolution"];
            scene.camera_.image_width_  = (int)resolution["width"];
            scene.camera_.image_height_ = (int)resolution["height"];

            scene.camera_.fov_ = (double)camera["fieldOfView"];

            scene.camera_.aspect_ratio_ =
                static_cast<double>(scene.camera_.image_width_) /
                static_cast<double>(scene.camera_.image_height_);
        } catch (const libconfig::SettingException &e) {
            std::clog << "[WARNING]: " << path << ": Couldn't load camera: " << e.what() << std::endl;
        }
    }

    if (root.exists("primitives")) {
        try {
            scene.parsePrimitives(root["primitives"]);
        } catch (const std::exception &e) {
            std::clog << "[WARNING]: " << path << ": Couldn't load primitives: " << e.what() << std::endl;
        }
    }

    if (root.exists("lights")) {
        try {
            scene.parseLights(root["lights"]);
        } catch (const std::exception &e) {
            std::clog << "[WARNING]: " << path << ": Couldn't load lights: " << e.what() << std::endl;
        }
    }
}

int main(int argc, char **argv)
{
    if (argc == 1) {
        display_help();
        return 84;
    }

    raytracer::Scene scene;

    try {
        parse_args(argc, argv, scene);
    } catch(...) {
        display_help();
        return 84;
    }

    parse_file(scene.config_file_, scene);

    scene.camera_.initialize();

    scene.renderScene();

    return 0;
}
