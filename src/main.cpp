#include <SFML/Graphics.hpp>
#include "ZLE.h"
#include <vector>
using namespace sf;
using namespace std;
//#define TIMERMODE
//#define CONTROLLABLE
//#define SWAPCOLORS
//#define BORNAMODE
#define FANCYMODE
bool Circle_Rectangle(const Vector2f& pos1, const float radius1, const FloatRect& rectangle)
{
    Vector2f tests = pos1;
    if (pos1.x < rectangle.position.x)
        tests.x = rectangle.position.x;
    else if (pos1.x > rectangle.position.x + rectangle.size.x)
        tests.x = rectangle.position.x + rectangle.size.x;

    if (pos1.y < rectangle.position.y)
        tests.y = rectangle.position.y;
    else if (pos1.y > rectangle.position.y + rectangle.size.y)
        tests.y = rectangle.position.y + rectangle.size.y;

    const Vector2f dist = sf::Vector2f(pos1.x - tests.x, pos1.y - tests.y);
    const float distanceSqr = (dist.x * dist.x) + (dist.y * dist.y);
    if (distanceSqr <= radius1 * radius1)
        return true;
    return false;
}
Vector2f normalize(const Vector2f& arg)
{
    const float len = arg.x * arg.x + arg.y * arg.y;
    if (len == 0.f)
        return {};
    return arg / sqrt(len);
}
class ToInfinity
{
    struct Ball
    {
        CircleShape ball;
        Vector2f dir;
        bool dead = false;
    };
    const int8_t ballCount = 4;
    //vector<Color> ballColors = { Color(255, 50, 40), Color(255, 255, 255), Color(242, 174, 14), Color(5, 107, 14) };
    //vector<Color> bgColor = { Color(0, 0, 0), Color(200, 30, 0), Color(200, 200, 200), Color(207, 154, 10), Color(11, 87, 18) };
    vector<Color> ballColors = { Color(255, 50, 40), Color(0x5AFFFFFF), Color(242, 174, 14), Color(5, 107, 14) };
    vector<Color> bgColor = { Color(0, 0, 0), Color(200, 30, 0), Color(0x99E6E6FF), Color(207, 154, 10), Color(11, 87, 18) };
    //vector<Color> ballColors;
    //vector<Color> bgColor;
    //vector<Vector2f> ballPos;
    const float ballSpeed = 800.f;
    const Vector2u canvasSize = Vector2u(1920, 1080);
    const Vector2u mapSize = Vector2u(16, 9) * 2U;
    const float ballRadius = (static_cast<float>(canvasSize.x) / mapSize.x) / 4;
    vector<Vector2f> ballPos = { Vector2f(canvasSize.x / 4, canvasSize.y / 4), Vector2f(canvasSize.x / 4 * 3, canvasSize.y / 4),
        Vector2f(canvasSize.x / 4, canvasSize.y / 4 * 3), Vector2f(canvasSize.x / 4 * 3, canvasSize.y / 4 * 3) };
    vector<vector<uint8_t>> map;
    RenderWindow window;
    VertexArray arr;
    VertexBuffer buff;
    vector<Ball> balls;
    View view;
    Font font;
    vector<Text> counters;
    vector<int32_t> totalTiles;
    int8_t highestID = 0;
    int8_t lowestID = 0;
    vector<zle::ParticleSystem> wallBreak;
    vector<zle::ParticleSystem> ballTrail;
    zle::ParticleSystem snowFlakeSystem;
    Clock snowFlakeClock;
    Texture circle;
    Texture snowFlakeTexture;
    Image img;

    const int32_t totalTimerCnt = 60;
    const int32_t swapColorsCnt = 40;
    unique_ptr<Text> timerText;
    Time timer = seconds(totalTimerCnt);
    Time swapColors = seconds(swapColorsCnt);

    Shader bgShader;
public:
    bool Collided(const int8_t ballID, Vector2i& collisionTile)
    {
        //collision
        const Vector2f tileSize = Vector2f(static_cast<float>(canvasSize.x) / mapSize.x, static_cast<float>(canvasSize.y) / mapSize.y);
        for (int8_t j = -1; j <= 1; j++)
        {
            const int32_t coordX = balls.at(ballID).ball.getPosition().x / tileSize.x + j;
            if (coordX < 0 || coordX >= mapSize.x)
                continue;
            for (int8_t k = -1; k <= 1; k++)
            {
                const int32_t coordY = balls.at(ballID).ball.getPosition().y / tileSize.y + k;
                if (coordY < 0 || coordY >= mapSize.y)
                    continue;
                const bool enemyColor = map.at(coordX).at(coordY) != ballID + 1;
                const bool collision = enemyColor && Circle_Rectangle(balls.at(ballID).ball.getPosition(), balls.at(ballID).ball.getRadius(),
                    FloatRect({tileSize.x * coordX, tileSize.y * coordY}, {tileSize.x, tileSize.y}));
                if (collision)
                {
                    collisionTile = Vector2i(coordX, coordY);
                    const uint8_t index = map.at(coordX).at(coordY);
                    for (int8_t i = 0; i < 20; i++)
                    {
                        Vector2f randPos;
                        randPos.x = coordX * tileSize.x + tileSize.x / 2 + (static_cast<float>(rand()) / RAND_MAX - 0.5f) * (tileSize.x - wallBreak.at(index).getStartSize());
                        randPos.y = coordY * tileSize.y + tileSize.y / 2 + (static_cast<float>(rand()) / RAND_MAX - 0.5f) * (tileSize.y - wallBreak.at(index).getStartSize());
                        wallBreak.at(index).setSpawnPosition(randPos);
                        wallBreak.at(index).Create();
                    }
                    return true;
                }
            }
        }
        return false;
    }
    void GenCircle()
    {
        img.resize(Vector2u(512, 512), Color::Transparent);
        for (int32_t i = 0; i < img.getSize().x; i++)
            for (int32_t j = 0; j < img.getSize().y; j++)
                if ((i - img.getSize().x / 2) * (i - img.getSize().x / 2) + (j - img.getSize().y / 2) * (j - img.getSize().y / 2) < 256 * 256)
                    img.setPixel(Vector2u(i, j), Color::White);
        circle.loadFromImage(img);
    }
    void Start()
    {
#ifdef SFML_SYSTEM_EMSCRIPTEN
        window.create(VideoMode(1920 * 4, 1080 * 4), "ToInfinity", Style::None);
#elif defined(SFML_SYSTEM_ESP32)
        window.create(VideoMode({160, 128}), "ToInfinity", Style::None, State::Fullscreen);
#else
        window.create(VideoMode({1920, 1080}), "ToInfinity", Style::None, State::Fullscreen);
#endif
        window.setVerticalSyncEnabled(true);

        //bgColor.emplace_back(Color::Black);
        //for (int i = 0; i < 20; i++)
        //{
        //    ballCount++;
        //    ballPos.emplace_back(Vector2f(canvasSize.x / 100 * (rand() % 100), canvasSize.y / 100 * (rand() % 100)));
        //    ballColors.emplace_back(Color(156 + rand() % 100, 156 + rand() % 100, 156 + rand() % 100));
        //    bgColor.emplace_back(Color(ballColors.back().r - 50, ballColors.back().g - 50, ballColors.back().b - 50));
        //}

        balls.resize(ballCount);
        wallBreak.resize(ballCount + 1);
        ballTrail.resize(ballCount);
        GenCircle();

        snowFlakeTexture.loadFromFile("Res/snowflake.png");
        snowFlakeSystem.setTexture(&snowFlakeTexture);
        snowFlakeSystem.setParticleType(zle::ParticleSystem::ParticleType::Quads);
        snowFlakeSystem.setCreateOnUpdate(false);
        snowFlakeSystem.setStartForce(Vector2f(0, 5));
        snowFlakeSystem.setStartSize(50);
        snowFlakeSystem.setEndSize(10);
        snowFlakeSystem.setLifeTime(25);
        snowFlakeSystem.setEndRotation(1080);
        snowFlakeSystem.setRandomStartSize(10);
        snowFlakeSystem.setFading(0.5);

        for (int8_t i = 0; i < balls.size(); i++)
        {
            balls.at(i).ball.setRadius(ballRadius);
            balls.at(i).ball.setPosition(ballPos.at(i));
            balls.at(i).ball.setOrigin({balls.at(i).ball.getRadius(), balls.at(i).ball.getRadius()});
            balls.at(i).dir = Vector2f(1 + rand() % 2 * -2, 1 + rand() % 2 * -2);
            balls.at(i).ball.move({(static_cast<float>(rand()) / RAND_MAX * 2 - 1) * canvasSize.x / 10.f,
                        (static_cast<float>(rand()) / RAND_MAX * 2 - 1) * canvasSize.y / 10.f});
            balls.at(i).ball.setFillColor(ballColors.at(i));
            ballTrail.at(i).loadFromFile("Res/ballTrail.psy");
            ballTrail.at(i).setTexture(&circle);
            ballTrail.at(i).useBothColors(false);
            ballTrail.at(i).setStartColor(ballColors.at(i));
            ballTrail.at(i).setCreateOnUpdate(false);
            ballTrail.at(i).setStartSize(balls.at(i).ball.getRadius() / 1.3f);
            ballTrail.at(i).setEndSize(balls.at(i).ball.getRadius() / 10);
            ballTrail.at(i).setLifeTime(0.3f);
        }
        for (int8_t i = 0; i < wallBreak.size(); i++)
        {
            wallBreak.at(i).loadFromFile("Res/wallBreak.psy");
            wallBreak.at(i).setCreateOnUpdate(false);
            wallBreak.at(i).setStartColor(bgColor[i]);
            wallBreak.at(i).setEndColor(bgColor[i]);
            wallBreak.at(i).setStartSize(static_cast<float>(canvasSize.x) / mapSize.x / 3);
            wallBreak.at(i).setMaxParticles(200);
        }
        wallBreak.at(0).setMaxParticles(1000);

        view = View(FloatRect({0, 0}, Vector2f(canvasSize.x, canvasSize.y)));
        map.resize(mapSize.x);
        for (auto& n : map)
            n.resize(mapSize.y);

        counters.resize(balls.size(), font);
        totalTiles.resize(balls.size());

        arr.resize(6 * mapSize.x * mapSize.y);
        arr.setPrimitiveType(PrimitiveType::Triangles);
        const Vector2f tileSize = Vector2f(static_cast<float>(canvasSize.x) / mapSize.x, static_cast<float>(canvasSize.y) / mapSize.y);
        for (int8_t i = 0; i < mapSize.x; i++)
            for (int8_t j = 0; j < mapSize.y; j++)
            {
                map.at(i).at(j) = 0;

                Vertex* ptr = &arr[(j + i * mapSize.y) * 6];
                ptr[0].position = Vector2f(tileSize.x * i, tileSize.y * j);
                ptr[1].position = Vector2f(tileSize.x * (i + 1), tileSize.y * j);
                ptr[2].position = Vector2f(tileSize.x * (i + 1), tileSize.y * (j + 1));
                ptr[3].position = Vector2f(tileSize.x * i, tileSize.y * (j + 1));
                for (int8_t k = 0; k < 4; k++)
                {
                    ptr[k].texCoords = ptr[k].position;
                    ptr[k].color = bgColor.at(map.at(i).at(j));
                }

                ptr[4] = ptr[0];
                ptr[5] = ptr[2];
            }
        buff.create(arr.getVertexCount());
        buff.setPrimitiveType(PrimitiveType::Triangles);
        buff.update(&arr[0]);

        font.openFromFile("Res/Montserrat.ttf");
        timerText = make_unique<Text>(font);
        timerText->setCharacterSize(50);
        timerText->setPosition(Vector2f(canvasSize.x / 30, canvasSize.y / 30));
        for (int8_t i = 0; i < counters.size(); i++)
        {
            counters.at(i).setFillColor(ballColors.at(i));
            counters.at(i).setOutlineColor(Color(255, 255, 255, 96));
            counters.at(i).setOutlineThickness(0);
            counters.at(i).setCharacterSize(80);
            counters.at(i).setPosition({canvasSize.x / 2 + (static_cast<float>(i) / (counters.size() - 1) - 0.5f) * canvasSize.x / 2, canvasSize.y / 10 * 9.f});

            totalTiles.at(i) = 0;
            counters.at(i).setString("0");
            counters.at(i).setOrigin({counters.at(i).getLocalBounds().size.x / 2, counters.at(i).getLocalBounds().size.y / 2});
        }
#ifdef FANCYMODE
        bgShader.loadFromFile("Res/defaultVertex.glsl", "Res/bgShader.glsl");
        bgShader.setUniform("goldColor", Glsl::Vec4(bgColor[3].r / 255.f, bgColor[3].g / 255.f, bgColor[3].b / 255.f, 1));
        bgShader.setUniform("whiteColor", Glsl::Vec4(bgColor[2].r / 255.f, bgColor[2].g / 255.f, bgColor[2].b / 255.f, 1));
        bgShader.setUniform("greenColor", Glsl::Vec4(bgColor[4].r / 255.f, bgColor[4].g / 255.f, bgColor[4].b / 255.f, 1));
#endif
        Update();
    }
    void Increment(int8_t i, const Vector2i& pos)
    {
        counters.at(i).setString(to_string(totalTiles.at(i)));
        counters.at(i).setOrigin({counters.at(i).getLocalBounds().size.x / 2.f, counters.at(i).getLocalBounds().size.y / 2.f});
    }
    void BallUpdate(const Time& delta)
    {
        bool collided = false;
        for (int8_t i = 0; i < ballCount; i++)
        {
            if (balls.at(i).dead)
                continue;
            const Vector2f prevPos = balls.at(i).ball.getPosition();
            bool changedX = false;
            bool changedY = false;
            Vector2i tileID;
            balls.at(i).ball.move({balls.at(i).dir.x * delta.asSeconds() * ballSpeed, 0.f});
            if (Collided(i, tileID))
            {
                changedX = true;
                balls.at(i).dir.x = -balls.at(i).dir.x;
                collided = true;
                Increment(i, tileID);

                map.at(tileID.x).at(tileID.y) = i + 1;
                for (int8_t j = 0; j < 6; j++)
                    arr[(tileID.y + tileID.x * mapSize.y) * 6 + j].color = bgColor.at(map.at(tileID.x).at(tileID.y));
            }
            if (balls.at(i).ball.getPosition().x - ballRadius < 0)
            {
                changedX = true;
                balls.at(i).dir.x = 1;
            }
            if (balls.at(i).ball.getPosition().x + ballRadius >= canvasSize.x)
            {
                changedX = true;
                balls.at(i).dir.x = -1;
            }
            if (changedX)
                balls.at(i).ball.move({balls.at(i).dir.x * delta.asSeconds() * ballSpeed, 0.f});

            balls.at(i).ball.move({0.f, balls.at(i).dir.y * delta.asSeconds() * ballSpeed});
            if (Collided(i, tileID))
            {
                changedY = true;
                balls.at(i).dir.y = -balls.at(i).dir.y;
                collided = true;
                Increment(i, tileID);

                map.at(tileID.x).at(tileID.y) = i + 1;
                for (int8_t j = 0; j < 6; j++)
                    arr[(tileID.y + tileID.x * mapSize.y) * 6 + j].color = bgColor.at(map.at(tileID.x).at(tileID.y));
            }
            if (balls.at(i).ball.getPosition().y - ballRadius < 0)
            {
                changedY = true;
                balls.at(i).dir.y = 1;
            }
            if (balls.at(i).ball.getPosition().y + ballRadius >= canvasSize.y)
            {
                changedY = true;
                balls.at(i).dir.y = -1;
            }
            if (changedY)
                balls.at(i).ball.move({0.f, balls.at(i).dir.y * delta.asSeconds() * ballSpeed});
            const float steps = 4.f;
            for (int8_t k = 0; k < steps; k++)
            {
                ballTrail.at(i).setSpawnPosition(prevPos + k / steps * (balls.at(i).ball.getPosition() - prevPos));
                ballTrail.at(i).Create();
                ballTrail.at(i).Update(delta / steps);
            }
        }
        for (int8_t i = 0; i < balls.size(); i++)
            totalTiles.at(i) = 0;
        for (int8_t i = 0; i < mapSize.x; i++)
            for (int8_t j = 0; j < mapSize.y; j++)
            {
                if (map.at(i).at(j) > 0)
                    totalTiles.at(map.at(i).at(j) - 1)++;
            }
        for (int8_t i = 0; i < balls.size(); i++)
        {
            if (balls.at(i).dead)
                continue;
            if (totalTiles.at(highestID) < totalTiles.at(i))
            {
                counters.at(highestID).setOutlineThickness(0);
                counters.at(i).setOutlineThickness(3);

                highestID = i;
            }
            if (totalTiles.at(lowestID) > totalTiles.at(i))
                lowestID = i;
        }
        if (collided)
            buff.update(&arr[0]);
    }
    void Update()
    {
        Clock clock;
        Time delta;
        Clock stopwatch;
        while (window.isOpen())
        {
            delta = clock.restart();
            while (auto m = window.pollEvent())
            {
#ifndef BORNAMODE
                if (m->is<Event::Closed>())
                    window.close();
                if (auto n = m->getIf<Event::KeyReleased>())
                {
                    if (n->code == Keyboard::Key::Escape)
                        window.close();
                }
#endif
            }
#ifdef FANCYMODE
            bgShader.setUniform("time", stopwatch.getElapsedTime().asSeconds());
            if (snowFlakeClock.getElapsedTime().asSeconds() > 1)
            {
                snowFlakeClock.restart();
                snowFlakeSystem.setSpawnPosition(Vector2f(rand() % canvasSize.x, -50));
                snowFlakeSystem.Create();
            }
            snowFlakeSystem.Update(delta);
#endif
#ifdef CONTROLLABLE
            Vector2f ball0New = Vector2f();
            Vector2f ball1New = Vector2f();
            Vector2f ball2New = Vector2f();
            if (Keyboard::isKeyPressed(Keyboard::Key::W))
                ball0New.y = -1;
            if (Keyboard::isKeyPressed(Keyboard::Key::A))
                ball0New.x = -1;
            if (Keyboard::isKeyPressed(Keyboard::Key::S))
                ball0New.y = 1;
            if (Keyboard::isKeyPressed(Keyboard::Key::D))
                ball0New.x = 1;
            if (Keyboard::isKeyPressed(Keyboard::Key::I))
                ball1New.y = -1;
            if (Keyboard::isKeyPressed(Keyboard::Key::J))
                ball1New.x = -1;
            if (Keyboard::isKeyPressed(Keyboard::Key::K))
                ball1New.y = 1;
            if (Keyboard::isKeyPressed(Keyboard::Key::L))
                ball1New.x = 1;
            if (Keyboard::isKeyPressed(Keyboard::NumpadKey::8))
                ball2New.y = -1;
            if (Keyboard::isKeyPressed(Keyboard::NumpadKey::4))
                ball2New.x = -1;
            if (Keyboard::isKeyPressed(Keyboard::NumpadKey::5))
                ball2New.y = 1;
            if (Keyboard::isKeyPressed(Keyboard::NumpadKey::6))
                ball2New.x = 1;
            if (ball0New.x != 0 || ball0New.y != 0)
                balls.at(0).dir = normalize(ball0New);
            if (ball1New.x != 0 || ball1New.y != 0)
                balls.at(1).dir = normalize(ball1New);
            if (ball2New.x != 0 || ball2New.y != 0)
                balls.at(2).dir = normalize(ball2New);
#endif
#ifdef SWAPCOLORS
            swapColors -= delta;
            if (swapColors < Time::Zero)
            {
                swapColors = seconds(swapColorsCnt);
                bgColor.push_back(bgColor.at(1));
                bgColor.erase(bgColor.begin() + 1);
                ballColors.push_back(ballColors.at(0));
                ballColors.erase(ballColors.begin());
                for (int8_t i = 0; i < ballCount; i++)
                {
                    balls.at(i).ball.setFillColor(ballColors.at(i));
                    ballTrail.at(i).setStartColor(ballColors.at(i));
                    wallBreak.at(i + 1).setStartColor(bgColor.at(i + 1));
                    wallBreak.at(i + 1).setEndColor(bgColor.at(i + 1));
                    counters.at(i).setFillColor(ballColors.at(i));
                }
                for (int8_t i = 0; i < mapSize.x; i++)
                    for (int8_t j = 0; j < mapSize.y; j++)
                    {
                        const uint8_t index = map.at(i).at(j);
                        if (index == 0)
                            continue;
                        for (int8_t k = 0; k < 6; k++)
                            arr[(i * mapSize.y + j) * 6 + k].color = bgColor.at(index);
                    }
            }
#endif
#ifdef TIMERMODE
            timer -= delta;
            if (timer < Time::Zero)
            {
                if (lowestID == highestID)
                    timer = Time::Zero;
                else
                {
                    balls.at(lowestID).dead = true;
                    for (int8_t i = 0; i < mapSize.x; i++)
                        for (int8_t j = 0; j < mapSize.y; j++)
                            if (map.at(i).at(j) == lowestID + 1)
                            {
                                map.at(i).at(j) = 0;
                                for (int8_t k = 0; k < 6; k++)
                                    arr[(i * mapSize.y + j) * 6 + k].color = bgColor.at(map.at(i).at(j));
                            }
                    lowestID = highestID;
                    timer = seconds(totalTimerCnt);
                }
            }
            timerText.setString(to_string(timer.asMilliseconds() / 1000) + "." + to_string(timer.asMilliseconds() % 1000 / 100));
#endif
            BallUpdate(delta);

            for (int8_t i = 0; i < wallBreak.size(); i++)
                wallBreak.at(i).Update(delta);

            window.clear(bgColor.at(2));
            window.setView(view);

            window.draw(snowFlakeSystem);
#ifdef FANCYMODE
            if (VertexBuffer::isAvailable())
                window.draw(buff, &bgShader);
            else
                window.draw(arr, &bgShader);
#else
            if (VertexBuffer::isAvailable())
                window.draw(buff);
            else
                window.draw(arr);
#endif

            for (int8_t i = 0; i < wallBreak.size(); i++)
                window.draw(wallBreak.at(i));
            for (int8_t i = 0; i < ballTrail.size(); i++)
            {
                if (balls.at(i).dead)
                    continue;
                window.draw(ballTrail.at(i));
            }

            for (auto& n : balls)
            {
                if (n.dead)
                    continue;
                window.draw(n.ball);
            }
            for (int8_t i = 0; i < balls.size(); i++)
            {
                if (balls.at(i).dead)
                    continue;
                window.draw(counters.at(i));
            }
            window.draw(*timerText);
            window.display();
        }
    }
};
int main()
{
    ToInfinity app;
    app.Start();
}