/***********************************************************************
    Brick Breaker using Raylib + OOP

    Workshop Version
    ----------------
    This project intentionally demonstrates:
    ✔ Encapsulation
    ✔ Inheritance
    ✔ Abstraction
    ✔ Polymorphism

    (Part 1)
************************************************************************/

#include <raylib.h>
#include <vector>
#include <iostream>

using namespace std;

//------------------------------------------------------------
// Window configuration
//------------------------------------------------------------

const int SCREEN_WIDTH = 1000;
const int SCREEN_HEIGHT = 700;

//------------------------------------------------------------
// Base Class
//
// Every object in the game has a position, size and color.
// Since every object is drawn differently, draw() and update()
// are left abstract.
//------------------------------------------------------------

class GameObject
{
protected:
    float x;
    float y;

    float width;
    float height;

    Color color;

public:

    GameObject(float x,
               float y,
               float width,
               float height,
               Color color)
    {
        this->x = x;
        this->y = y;
        this->width = width;
        this->height = height;
        this->color = color;
    }

    // Virtual destructor is important when deleting derived objects
    virtual ~GameObject()
    {
        cout << "GameObject destroyed\n";
    }

    virtual void update() = 0;
    virtual void draw() = 0;

    Rectangle getRectangle()
    {
        return {x, y, width, height};
    }
};



//============================================================
// Paddle
//============================================================

class Paddle : public GameObject
{
private:

    float speed;

public:

    Paddle(float x, float y)
        : GameObject(x, y, 140, 20, BLUE)
    {
        speed = 8.0f;
    }

    void update() override
    {
        // Keyboard controls
        if (IsKeyDown(KEY_LEFT))
            x -= speed;

        if (IsKeyDown(KEY_RIGHT))
            x += speed;

        // Prevent the paddle from leaving the screen
        if (x < 0)
            x = 0;

        if (x + width > SCREEN_WIDTH)
            x = SCREEN_WIDTH - width;
    }

    void draw() override
    {
        DrawRectangleRec(getRectangle(), color);
    }

    float getCenterX()
    {
        return x + width / 2;
    }
};



//============================================================
// Ball
//============================================================

class Ball : public GameObject
{
private:

    float velocityX;
    float velocityY;

    float radius;

public:

    Ball(float x, float y)
        : GameObject(x, y, 20, 20, RED)
    {
        radius = 10;

        velocityX = 5;
        velocityY = -5;
    }

    void update() override
    {
        x += velocityX;
        y += velocityY;

        // Bounce from left wall
        if (x <= 0)
        {
            x = 0;
            velocityX *= -1;
        }

        // Bounce from right wall
        if (x + width >= SCREEN_WIDTH)
        {
            x = SCREEN_WIDTH - width;
            velocityX *= -1;
        }

        // Bounce from top wall
        if (y <= 0)
        {
            y = 0;
            velocityY *= -1;
        }
    }

    void draw() override
    {
        DrawCircle(
            x + radius,
            y + radius,
            radius,
            color);
    }

    //--------------------------------------------------------
    // Collision response helpers
    //--------------------------------------------------------

    void bounceX()
    {
        velocityX *= -1;
    }

    void bounceY()
    {
        velocityY *= -1;
    }

    //--------------------------------------------------------
    // Small interface exposing only what Game needs.
    // Internal velocity remains encapsulated.
    //--------------------------------------------------------

    void setVelocityX(float value)
    {
        velocityX = value;
    }

    float getVelocityX()
    {
        return velocityX;
    }

    float getVelocityY()
    {
        return velocityY;
    }

    float getCenterX()
    {
        return x + radius;
    }

    float getCenterY()
    {
        return y + radius;
    }

    bool isOutOfBounds()
    {
        return y > SCREEN_HEIGHT;
    }
};
//============================================================
// Brick
//============================================================

class Brick : public GameObject
{
private:
    bool destroyed;

public:

    Brick(float x, float y, Color color)
        : GameObject(x, y, 70, 25, color)
    {
        destroyed = false;
    }

    void update() override
    {
        // Bricks do not move, but we still implement update()
        // because GameObject requires every derived class to have it.
    }

    void draw() override
    {
        if (!destroyed)
        {
            DrawRectangleRec(getRectangle(), color);
            DrawRectangleLinesEx(getRectangle(), 2, BLACK);
        }
    }

    bool isDestroyed()
    {
        return destroyed;
    }

    void destroy()
    {
        destroyed = true;
    }
};



//============================================================
// Game
//
// The Game class owns all game objects.
// This is an example of composition ("has-a" relationship).
//============================================================

class Game
{
private:

    Paddle* paddle;
    Ball* ball;

    vector<Brick*> bricks;

    // Used only to demonstrate runtime polymorphism.
    vector<GameObject*> gameObjects;

public:

    Game()
    {
        //----------------------------------------------------
        // Dynamic allocation
        //----------------------------------------------------

        paddle = new Paddle(
            SCREEN_WIDTH / 2 - 70,
            SCREEN_HEIGHT - 60);

        ball = new Ball(
            SCREEN_WIDTH / 2,
            SCREEN_HEIGHT - 90);

        //----------------------------------------------------
        // Polymorphism:
        // Different objects stored as GameObject pointers.
        //----------------------------------------------------

        gameObjects.push_back(paddle);
        gameObjects.push_back(ball);

        //----------------------------------------------------
        // Create brick layout
        //----------------------------------------------------

        Color colors[5] =
        {
            RED,
            ORANGE,
            YELLOW,
            GREEN,
            SKYBLUE
        };

        const int rows = 5;
        const int cols = 10;

        float startX = 110;
        float startY = 70;

        for (int r = 0; r < rows; r++)
        {
            for (int c = 0; c < cols; c++)
            {
                Brick* brick =
                    new Brick(
                        startX + c * 75,
                        startY + r * 30,
                        colors[r]);

                bricks.push_back(brick);

                // Since Brick also inherits GameObject,
                // it can be stored in the same container.
                gameObjects.push_back(brick);
            }
        }
    }

    //--------------------------------------------------------
    // Destructor
    //--------------------------------------------------------

    ~Game()
    {
        delete paddle;
        delete ball;

        for (Brick* brick : bricks)
            delete brick;
    }

    //--------------------------------------------------------
    // Ball-Paddle collision
    //--------------------------------------------------------

    void handlePaddleCollision()
    {
        if (CheckCollisionRecs(
                ball->getRectangle(),
                paddle->getRectangle()))
        {
            ball->bounceY();

            //------------------------------------------------
            // Depending on where the ball hits,
            // give it a different X velocity.
            //------------------------------------------------

            float offset =
                ball->getCenterX() -
                paddle->getCenterX();

            ball->setVelocityX(offset * 0.08f);
        }
    }

    //--------------------------------------------------------
    // Ball-Brick collision
    //--------------------------------------------------------

    void handleBrickCollision()
    {
        for (Brick* brick : bricks)
        {
            if (brick->isDestroyed())
                continue;

            if (CheckCollisionRecs(
                    ball->getRectangle(),
                    brick->getRectangle()))
            {
                brick->destroy();

                ball->bounceY();

                break;
            }
        }
    }

    //--------------------------------------------------------
    // Update game state
    //--------------------------------------------------------

    void update()
    {
        // Every object updates itself.
        // We don't care what type it is.

        for (GameObject* object : gameObjects)
        {
            object->update();
        }

        handlePaddleCollision();
        handleBrickCollision();

        if (ball->isOutOfBounds())
        {
            cout << "Game Over\n";
        }
    }

    //--------------------------------------------------------
    // Draw everything
    //--------------------------------------------------------

    void draw()
    {
        for (GameObject* object : gameObjects)
        {
            object->draw();
        }

        DrawText(
            "Brick Breaker - OOP Demo",
            20,
            20,
            24,
            DARKGRAY);
    }
};
//============================================================
// main()
//============================================================

int main()
{
    //--------------------------------------------------------
    // Initialize Raylib
    //--------------------------------------------------------

    InitWindow(
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        "Brick Breaker - OOP Workshop");

    SetTargetFPS(60);

    //--------------------------------------------------------
    // The Game object owns everything else.
    // When it goes out of scope, its destructor
    // automatically frees all allocated memory.
    //--------------------------------------------------------

    Game game;

    //--------------------------------------------------------
    // Main Game Loop
    //--------------------------------------------------------

    while (!WindowShouldClose())
    {
        //--------------------------
        // Update
        //--------------------------

        game.update();

        //--------------------------
        // Draw
        //--------------------------

        BeginDrawing();

        ClearBackground(RAYWHITE);

        game.draw();

        EndDrawing();
    }

    //--------------------------------------------------------
    // Cleanup
    //--------------------------------------------------------

    CloseWindow();

    return 0;
}
