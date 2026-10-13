#include <atomic>
#include <iostream>
#include "draw.hpp"
#include <SFML/Graphics.hpp>

static bool poll_close(sf::RenderWindow &window)
{
    while (const std::optional<sf::Event> ev = window.pollEvent()) {
        if (ev->is<sf::Event::Closed>()) return true;
        if (const auto *key = ev->getIf<sf::Event::KeyPressed>())
            if (key->code == sf::Keyboard::Key::Escape) return true;
    }
    return false;
}

static void upload_row(sf::VertexArray &pxs, const RenderBuffer &buf, int y)
{
    for (int x = 0; x < buf.w; ++x) {
        const color_t &c = buf.colors[y][x];
        pxs[y * buf.w + x].color = sf::Color(c.r_, c.g_, c.b_, c.a_);
    }
}

static void upload_all_rows(sf::VertexArray &pxs, const RenderBuffer &buf)
{
    for (int y = 0; y < buf.h; ++y)
        upload_row(pxs, buf, y);
}

void draw_sfml_live(RenderBuffer &buf)
{
    const int w = buf.w, h = buf.h;

    sf::RenderWindow window(
        sf::VideoMode({static_cast<unsigned>(w), static_cast<unsigned>(h)}),
        "Render preview");

    sf::Font font;
    if (!font.openFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"))
        std::clog << "[WARNING] Font not found" << std::endl;
    sf::Text status_text(font, "Waiting for shader...", 30);
    status_text.setFillColor(sf::Color::White);
    status_text.setPosition({10.f, 10.f});

    sf::VertexArray pxs(sf::PrimitiveType::Points, static_cast<std::size_t>(w * h));
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
            pxs[y * w + x].position = {static_cast<float>(x), static_cast<float>(y)};

    int rows_uploaded = 0;

    while (window.isOpen()) {
        if (poll_close(window)) { window.close(); break; }

        if (buf.reset_rows.exchange(false, std::memory_order_acquire))
            rows_uploaded = 0;

        while (rows_uploaded < h &&
               buf.row_ready[rows_uploaded].load(std::memory_order_acquire))
            upload_row(pxs, buf, rows_uploaded++);

        if (buf.shaders_done.load(std::memory_order_acquire)) {
            upload_all_rows(pxs, buf);
            window.clear(); window.draw(pxs); window.display();
            while (window.isOpen())
                if (poll_close(window)) window.close();
            return;
        }

        window.clear();
        if (rows_uploaded == h) window.draw(status_text);
        window.draw(pxs);
        window.display();
    }
}
