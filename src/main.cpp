#include <SFML/Graphics.hpp>
#include <map>
#include <filesystem>
#include <stdexcept>
#include <iostream>
#include <optional>

auto window = sf::RenderWindow(sf::VideoMode({640, 640}), "CMake SFML Project");

const float TIME_STEP = 1.f / 60.f; // 60 updates por segundo

class TextureManager {
    public:
        static sf::Texture& getTexture(const std::filesystem::path &filename)
        {
            // creates a static map to cache textures
            // this avoids loading the same texture multiple times
            // and improves performance by reusing loaded textures
            static std::map<std::filesystem::path, sf::Texture> textures;

            auto it = textures.find(filename);
            if (it != textures.end())
            {
                return it->second;
            }
            else
            {
                sf::Texture &texture = textures[filename];
                if (!texture.loadFromFile(filename))
                {
                    throw std::runtime_error("Failed to load texture from " + filename.string());
                }
                return texture;
            }
        }
};

class SpriteManager {
    public:
        static sf::Sprite createSprite(const std::filesystem::path &filename)
        {
            sf::Texture &texture = TextureManager::getTexture(filename);
            return sf::Sprite(texture);
        }
};

class MovableEntity : public sf::Drawable {
    protected:
        sf::Sprite sprite;
        sf::Transformable transform;
        float xSpeed = 1.f; // speed of the entity on the x-axis
        float ySpeed = 32.f; // speed of the entity on the y-axis

    public:
        bool moveLeft = false;
        bool moveRight = false;
        bool moveUp = false;
        bool moveDown = false;
        MovableEntity(const std::filesystem::path &assetPath)
            : sprite(SpriteManager::createSprite(assetPath))
        {
        }

        virtual void update(float deltaTime)
        {
            float dx = 0.f;
            float dy = 0.f;
            if (moveLeft) dx -= 1.f;
            if (moveRight) dx += 1.f;
            if (moveUp) dy -= 1.f;
            if (moveDown) dy += 1.f;

            // move the entity using the separate transform
            transform.move(sf::Vector2f{dx * xSpeed * deltaTime, dy * ySpeed * deltaTime});

            // use transformed global bounds and SFML3 FloatRect members (position, size)
            sf::FloatRect bounds = getGlobalBounds();
            auto pos = transform.getPosition();

            if (!window.isOpen()) return; // Prevent segfault if window is not open

            if (bounds.position.x < 0.f) {
                transform.setPosition(sf::Vector2f(bounds.size.x / 2.f, pos.y));
            } else if (bounds.position.x + bounds.size.x > window.getSize().x) {
                transform.setPosition(sf::Vector2f(window.getSize().x - bounds.size.x / 2.f, pos.y));
            }

            if (bounds.position.y < 0.f) {
                transform.setPosition(sf::Vector2f(transform.getPosition().x, bounds.size.y / 2.f));
            } else if (bounds.position.y + bounds.size.y > window.getSize().y) {
                transform.setPosition(sf::Vector2f(transform.getPosition().x, window.getSize().y - bounds.size.y / 2.f));
            }
        }

        void draw(sf::RenderTarget &target, sf::RenderStates states) const override
        {
            states.transform *= transform.getTransform();
            target.draw(sprite, states);
        }

        void setPosition(const sf::Vector2f& position)
        {
            transform.setPosition(position);
        }

        sf::Vector2f getPosition() const
        {
            return transform.getPosition();
        }
        
        // void moveLeft()
        // {
        //     auto newPosition = transform.getPosition() + sf::Vector2f{-xSpeed, 0};
        //     if (!isOutOfBounds(newPosition))
        //     {
        //         transform.move({-xSpeed, 0});
        //     }
        // }
        // void moveRight()
        // {
        //     auto newPosition = transform.getPosition() + sf::Vector2f{xSpeed, 0};
        //     if (!isOutOfBounds(newPosition))
        //     {
        //         transform.move({xSpeed, 0});
        //     }
        // }
        // void moveUp()
        // {
        //     auto newPosition = transform.getPosition() + sf::Vector2f{0, -ySpeed};
        //     if (!isOutOfBounds(newPosition))
        //     {
        //         transform.move({0, -ySpeed});
        //     }
        // }
        // void moveDown()
        // {
        //     auto newPosition = transform.getPosition() + sf::Vector2f{0, ySpeed};
        //     if (!isOutOfBounds(newPosition))
        //     {
        //         transform.move({0, ySpeed});
        //     }
        // }

        sf::FloatRect getGlobalBounds() const
        {
            sf::FloatRect bounds = sprite.getGlobalBounds();

            return transform.getTransform().transformRect(bounds);
        }

        bool contains(const MovableEntity& other) const
        {
            auto bounds = getGlobalBounds();
            auto otherBounds = other.getGlobalBounds();

            if (bounds.findIntersection(otherBounds)) {
                return true;
            };

            return false;
        }

        bool isOutOfXBounds(const sf::Vector2f& position) const
        {
            if (!window.isOpen()) return false;
            return position.x < 0 || position.x > window.getSize().x - sprite.getGlobalBounds().size.x;
        }

        bool isOutOfYBounds(const sf::Vector2f& position) const
        {
            if (!window.isOpen()) return false;
            return position.y < 0 || position.y > window.getSize().y - sprite.getGlobalBounds().size.y;
        }

        bool isOutOfBounds(const sf::Vector2f& position) const
        {
            return isOutOfXBounds(position) ||
                   isOutOfYBounds(position);
        }

        bool isOutOfXBounds() const
        {
            return isOutOfXBounds(transform.getPosition());
        }
        bool isOutOfYBounds() const
        {
            return isOutOfYBounds(transform.getPosition());
        }
        bool isOutOfBounds() const
        {
            return isOutOfBounds(transform.getPosition());
        }

        void setXSpeed(float newSpeed)
        {
            xSpeed = newSpeed;
        }
        
        void setYSpeed(float newSpeed)
        {
            ySpeed = newSpeed;
        }

        float getXSpeed() const
        {
            return xSpeed;
        }
        float getYSpeed() const
        {
            return ySpeed;
        }
};

class Bullet : public MovableEntity {
    public:
        Bullet(const sf::Vector2f& position, std::filesystem::path assetPath = "assets/bullet.png")
            : MovableEntity(assetPath)
        {
            setPosition(position);
            setYSpeed(-5.f); // Bullet moves upward
        }

        void move() {
            transform.move(sf::Vector2f{0.f, getYSpeed()});
        }
};

class Ship : public MovableEntity {
    private:
        std::vector<Bullet> bullets;
        float shootCooldown = 0.f;

    public:
        bool shooting = false;
        Ship(const std::filesystem::path &assetPath = "assets/ship.png")
            : MovableEntity(assetPath)
        {
            setXSpeed(5.f);
            setYSpeed(5.f);
        }

        void update(float deltaTime) override
        {
            MovableEntity::update(deltaTime);
            shootCooldown -= deltaTime;
            if (shooting && shootCooldown <= 0.f) {
                shoot();
                shootCooldown = 0.3f; // Reset cooldown after shooting
            }
        }

        const std::vector<Bullet>& getBullets() const
        {
            return bullets;
        }

        void shoot()
        {
            bullets.emplace_back(getPosition());
        }

        std::vector<Bullet>& getBullets()
        {
            return bullets;
        }

        void drawBullets()
        {
            for (size_t i = 0; i < bullets.size(); ++i) {
                bullets[i].move();
                if (bullets[i].isOutOfBounds()) {
                    bullets.erase(bullets.begin() + i);
                    --i;
                } else {
                    window.draw(bullets[i]);
                }
            }
        }
};

class Alien : public MovableEntity {
    public:
        Alien(const std::filesystem::path &assetPath = "assets/alien.png")
            : MovableEntity(assetPath){}

        void move() {
            auto newPosition = transform.getPosition() + sf::Vector2f{xSpeed, 0};
            if (isOutOfBounds(newPosition))
            {
                // move down a bit and invert direction
                transform.move(sf::Vector2f{0.f, 10.f});
                setXSpeed(-getXSpeed());
            }
            transform.move(sf::Vector2f{getXSpeed(), 0.f});
        }
};



Ship ship;
std::array<Alien, 5> aliens;
    
void update(float deltaTime)
{
    // Aqui você pode atualizar a lógica do jogo, como movimentação de entidades, colisões, etc.
    // Por exemplo, mover os aliens ou atualizar a posição do navio.
    // Atualiza a posição do navio
    
    ship.update(deltaTime);
    for (auto &alien : aliens) alien.update(deltaTime);
    for (auto &bullet : ship.getBullets()) bullet.update(deltaTime);
}

void render(sf::RenderWindow &window)
{
    window.draw(ship);
    for (auto &alien : aliens) window.draw(alien);
    for (auto &bullet : ship.getBullets()) window.draw(bullet);
}

int main()
{
    try {
        window.setFramerateLimit(60);
        sf::Clock clock;
        float accumulator = 0.0f;
        float currentTime = clock.getElapsedTime().asSeconds();

        bool running = true;

        auto desktop = sf::VideoMode::getDesktopMode();
        int halfMonitorWidth = (desktop.size.x - window.getSize().x) / 2;
        int halfMonitorHeight = (desktop.size.y - window.getSize().y) / 2;
        window.setPosition(sf::Vector2i(halfMonitorWidth, halfMonitorHeight));

        float centerX = (window.getSize().x - 32) / 2;
        float centerY = (window.getSize().y - 32) / 2;
        
        ship.setPosition({centerX, centerY + 200});

        float startX = 100.0f; // Starting X position
        float startY = 200.0f; // Y position for all aliens
        float spacing = 50.0f; // Space between aliens
        
        for (size_t i = 0; i < aliens.size(); ++i)
        {
            aliens[i].setPosition({startX + i * spacing, startY});
        }

        while (running)
        {
            float newTime = clock.getElapsedTime().asSeconds();
            float frameTime = newTime - currentTime;
            if (frameTime > 0.25f) frameTime = 0.25f; // evita travar se alt-tab
            currentTime = newTime;
            accumulator += frameTime;

            while (const std::optional<sf::Event> event = window.pollEvent())
            {
                if (event->is<sf::Event::Closed>())
                {
                    window.close();
                }

                if (const auto* keyPress = event->getIf<sf::Event::KeyPressed>()) {
                    if (keyPress->code == sf::Keyboard::Key::Left) ship.moveLeft = true;
                    if (keyPress->code == sf::Keyboard::Key::Right) ship.moveRight = true;
                    if (keyPress->code == sf::Keyboard::Key::Up) ship.moveUp = true;
                    if (keyPress->code == sf::Keyboard::Key::Down) ship.moveDown = true;
                    if (keyPress->code == sf::Keyboard::Key::Space) ship.shooting = true;
                }

                if (const auto* keyRelease = event->getIf<sf::Event::KeyReleased>()) {
                    if (keyRelease->code == sf::Keyboard::Key::Left) ship.moveLeft = false;
                    if (keyRelease->code == sf::Keyboard::Key::Right) ship.moveRight = false;
                    if (keyRelease->code == sf::Keyboard::Key::Up) ship.moveUp = false;
                    if (keyRelease->code == sf::Keyboard::Key::Down) ship.moveDown = false;
                    if (keyRelease->code == sf::Keyboard::Key::Space) ship.shooting = false;
                }
            }

            while (accumulator >= TIME_STEP) {
                update(TIME_STEP);
                accumulator -= TIME_STEP;
            }

            window.clear(sf::Color::Black);
            render(window);
            window.display();

            // ship.drawBullets();


            // aliens loop
            // for (size_t i = 0; i < aliens.size(); ++i)
            // {
            //     aliens[i].move();
            //     window.draw(aliens[i]);

            //     if (aliens[i].contains(ship))
            //     {
            //         std::cout << "Ship hit by alien!" << std::endl;
            //         // Handle collision with ship
            //         // For now, we just close the window
            //         window.close();
            //     }

            //     std::vector<Bullet> &bullets = ship.getBullets();
            //     for (size_t j = 0; j < bullets.size(); ++j)
            //     {
            //         if (aliens[i].contains(bullets[j]))
            //         {
            //             aliens[i] = Alien(); // Reset the alien
            //             break; // Exit the loop to avoid accessing removed alien
            //         }
            //     }

            // }

            return 0;

        }
    } catch (const std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
        return 1;
    }
}
