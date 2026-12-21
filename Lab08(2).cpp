

#include <iostream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <SFML/Graphics.hpp>
#include <SFPhysics.h>

using namespace std;
using namespace sf;
using namespace sfp;

const float KB_SPEED = 0.2f;
const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;
const int TOTAL_SHOTS = 5;
const int DUCK_SPAWN_MS = 1300;

void LoadTex(Texture& tex, const string& filename) {
    if (!tex.loadFromFile(filename)) {
        cout << "Could not load " << filename << endl;
        exit(1);
    }
}

Vector2f GetTextSize(const Text& text) {
    FloatRect r = text.getGlobalBounds();
    return Vector2f(r.width, r.height);
}

void MoveCrossbow(PhysicsSprite& crossbow, int elapsedMS) {
    Vector2f newPos = crossbow.getCenter();
    if (Keyboard::isKeyPressed(Keyboard::Left))
        newPos.x -= KB_SPEED * elapsedMS;
    if (Keyboard::isKeyPressed(Keyboard::Right))
        newPos.x += KB_SPEED * elapsedMS;

    const float halfWidth = crossbow.getSize().x / 2.0f;
    if (newPos.x < halfWidth) newPos.x = halfWidth;
    if (newPos.x > WINDOW_WIDTH - halfWidth) newPos.x = WINDOW_WIDTH - halfWidth;
    crossbow.setCenter(newPos);
}

int main() {
    srand(static_cast<unsigned int>(time(nullptr)));

    RenderWindow window(VideoMode(WINDOW_WIDTH, WINDOW_HEIGHT), "Duck Hunter");
    window.setFramerateLimit(60);
    World world(Vector2f(0, 0));

    Texture crossbowTex, arrowTex, duckTex;
    LoadTex(crossbowTex, "images/crossbow.png");
    LoadTex(arrowTex, "images/arrow.png");
    LoadTex(duckTex, "images/duck.png");

    Font font;
    if (!font.loadFromFile("arial.ttf")) {
        cout << "Could not load arial.ttf" << endl;
        return 1;
    }

    PhysicsSprite crossbow;
    crossbow.setTexture(crossbowTex);
    Vector2f crossbowSize = crossbow.getSize();
    crossbow.setCenter(Vector2f(WINDOW_WIDTH / 2.0f,
        WINDOW_HEIGHT - crossbowSize.y / 2.0f));

    PhysicsSprite arrow;
    arrow.setTexture(arrowTex);
    bool drawingArrow = false;

    PhysicsRectangle top;
    top.setSize(Vector2f(WINDOW_WIDTH, 10));
    top.setCenter(Vector2f(WINDOW_WIDTH / 2.0f, 5));
    top.setStatic(true);
    world.AddPhysicsBody(top);

    PhysicsRectangle right;
    right.setSize(Vector2f(10, WINDOW_HEIGHT));
    right.setCenter(Vector2f(WINDOW_WIDTH - 5, WINDOW_HEIGHT / 2.0f));
    right.setStatic(true);
    world.AddPhysicsBody(right);

    PhysicsShapeList<PhysicsSprite> ducks;
    int score = 0;
    int shotsLeft = TOTAL_SHOTS;
    bool gameOver = false;
    bool spaceWasDown = false;
    int spawnCountdown = 500;


    top.onCollision = [&drawingArrow, &world, &arrow](PhysicsBodyCollisionResult result) {
        if (drawingArrow && result.object2 == arrow) {
            drawingArrow = false;
            world.RemovePhysicsBody(arrow);
        }
        };

    Clock clock;
    Time lastTime = clock.getElapsedTime();

    while (window.isOpen()) {
        Event event;
        while (window.pollEvent(event)) {
            if (event.type == Event::Closed)
                window.close();
        }

        bool spaceDown = Keyboard::isKeyPressed(Keyboard::Space);
        bool newSpacePress = spaceDown && !spaceWasDown;
        spaceWasDown = spaceDown;

        Time currentTime = clock.getElapsedTime();
        int deltaMS = (currentTime - lastTime).asMilliseconds();
        if (deltaMS > 9) {
            lastTime = currentTime;

            if (gameOver) {

                if (newSpacePress) window.close();
            }
            else {
                world.UpdatePhysics(deltaMS);
                MoveCrossbow(crossbow, deltaMS);

                spawnCountdown -= deltaMS;
                if (spawnCountdown <= 0) {
                    PhysicsSprite& duck = ducks.Create();
                    duck.setTexture(duckTex);
                    Vector2f duckSize = duck.getSize();
                    float y = 75.0f + static_cast<float>(rand() % 250);
                    duck.setCenter(Vector2f(-duckSize.x / 2.0f, y));
                    duck.setVelocity(Vector2f(0.22f + (rand() % 12) / 100.0f, 0));
                    world.AddPhysicsBody(duck);

                    PhysicsSprite* duckPtr = &duck;
                    duck.onCollision = [&world, &ducks, &score, &drawingArrow,
                        &arrow, &right, duckPtr](PhysicsBodyCollisionResult result) {
                        if (result.object2 == arrow && drawingArrow) {
                            drawingArrow = false;
                            world.RemovePhysicsBody(arrow);
                            world.RemovePhysicsBody(*duckPtr);
                            ducks.QueueRemove(*duckPtr);
                            score += 10;
                        }
                        else if (result.object2 == right) {
                            world.RemovePhysicsBody(*duckPtr);
                            ducks.QueueRemove(*duckPtr);
                        }
                        };

                    spawnCountdown = DUCK_SPAWN_MS;
                }

                if (newSpacePress && !drawingArrow && shotsLeft > 0) {
                    drawingArrow = true;
                    --shotsLeft;
                    arrow.setCenter(crossbow.getCenter());
                    arrow.setVelocity(Vector2f(0, -0.85f));
                    world.AddPhysicsBody(arrow);
                }

                if (shotsLeft == 0 && !drawingArrow)
                    gameOver = true;

                ducks.DoRemovals();
            }

            window.clear(Color(135, 206, 235));


            RectangleShape ground(Vector2f(WINDOW_WIDTH, 45));
            ground.setPosition(0, WINDOW_HEIGHT - 45);
            ground.setFillColor(Color(75, 160, 70));
            window.draw(ground);

            for (PhysicsShape& shape : ducks)
                window.draw(static_cast<PhysicsSprite&>(shape));

            if (drawingArrow) window.draw(arrow);
            window.draw(crossbow);

            Text scoreText;
            scoreText.setFont(font);
            scoreText.setCharacterSize(24);
            scoreText.setFillColor(Color::Black);
            scoreText.setString("Score: " + to_string(score));
            scoreText.setPosition(650, 555);
            window.draw(scoreText);

            Text shotsText;
            shotsText.setFont(font);
            shotsText.setCharacterSize(24);
            shotsText.setFillColor(Color::Black);
            shotsText.setString("Arrows: " + to_string(shotsLeft));
            shotsText.setPosition(10, 555);
            window.draw(shotsText);

            if (gameOver) {
                Text gameOverText;
                gameOverText.setFont(font);
                gameOverText.setCharacterSize(54);
                gameOverText.setStyle(Text::Bold);
                gameOverText.setFillColor(Color::Black);
                gameOverText.setString("GAME OVER");
                Vector2f textSize = GetTextSize(gameOverText);
                gameOverText.setPosition((WINDOW_WIDTH - textSize.x) / 2.0f,
                    (WINDOW_HEIGHT - textSize.y) / 2.0f);
                window.draw(gameOverText);
            }

            window.display();
        }
    }

    return 0;
}
