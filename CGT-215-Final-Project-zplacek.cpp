#include <iostream>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <SFPhysics.h>

using namespace std;
using namespace sf;
using namespace sfp;

// SETUP //

// window size //
const int WINDOW_WIDTH = 1000;
const int WINDOW_HEIGHT = 700;

// mario movement //
const float MOVE_SPEED = 0.40f;
const float JUMP_FORCE = -0.35f;

// barrel settings //
const float BARREL_SPEED = 0.15f;
const int BARREL_DELAY_MS = 3500;

// stamina system //
const float MAX_STAMINA = 100.0f;
const float CLIMB_COST = 20.0f;
const float JUMP_COST = 10.0f;
const float STAMINA_REGEN = 8.0f;

// utility functions //
void LoadTex(Texture& tex, string filename) 
{
    if (!tex.loadFromFile(filename)) 
    {
        cout << "Could not load " 
            << filename << endl;
    }
}

// PLAYER CLASS //

class Player
{
public:

    // mario sprite //
    PhysicsSprite mario;

    // gameplay stats //
    int lives;
    int score; 

    // stamina //
    float stamina;

    // movement //
    bool climbing;
    bool jumping;

	// player constructor //
    Player()
    {
        lives = 3;
        score = 0;
        stamina = MAX_STAMINA;
        climbing = false;
        jumping = false;
    }
};


// PROGRAM //

int main()
{
    RenderWindow window( // creating window
        VideoMode(WINDOW_WIDTH, WINDOW_HEIGHT),
        "Donkey Kong Revised"); // alpha title

    World world(Vector2f(0, 0.0008f)); // gravity

    Player player; // player (mario)

    // game state variables//
	bool gameStarted = false;
    bool gameOver = false;
    bool gameWon = false;
    bool Restart = false;
    bool walkingSoundPlaying = false;

    //font//
    Font fnt;

    if (!fnt.loadFromFile("arial.ttf")) 
    {
        cout << "Could not load font."
            << endl;

        exit(3);
    }

    // CHARACTERS //

    // mario //
    Texture marioTex;
    LoadTex(marioTex, "images/mario.png");
    player.mario.setTexture(marioTex);
    player.mario.setCenter(Vector2f(115, 613)); // setting mario's position @ bottom left of screen
    world.AddPhysicsBody(player.mario); 

    // donkey kong //
    Texture dkTex;
    LoadTex(dkTex, "images/donkeykong.png");
    PhysicsSprite donkeyKong;
    donkeyKong.setTexture(dkTex);
    donkeyKong.setCenter(Vector2f(190, 80)); // setting donkey kong's position @ top left of screen

    // pauline //
    Texture paulineTex;
    LoadTex(paulineTex, "images/pauline.png");
    PhysicsSprite pauline;
    pauline.setTexture(paulineTex);
    pauline.setCenter(Vector2f(350, 107)); // setting pauline's position next to donkey kong
    pauline.setStatic(true);
    world.AddPhysicsBody(pauline);

    // SOUND EFFECTS //

    SoundBuffer jumpBuffer;
    SoundBuffer walkBuffer;
    SoundBuffer diedBuffer;

    jumpBuffer.loadFromFile("Jumping.wav");
    walkBuffer.loadFromFile("Walking.wav");
    diedBuffer.loadFromFile("Died.wav");

    Sound jumpSound;
    Sound walkSound;
    Sound diedSound;

    jumpSound.setBuffer(jumpBuffer);
    walkSound.setBuffer(walkBuffer);
	walkSound.setLoop(true);
    diedSound.setBuffer(diedBuffer);
 
    jumpSound.setVolume(50);
    walkSound.setVolume(30);
    diedSound.setVolume(70);

    // PLATFORMS //

    // ground level //
    PhysicsRectangle platform1; // creating a physics rectangle for the ground
    platform1.setSize(Vector2f(900, 20)); // size of ground platform
    platform1.setCenter(Vector2f(500, 650)); // center of ground platform
    platform1.setStatic(true); // ground platform is now static
    world.AddPhysicsBody(platform1); // adding ground platform to the physics world

    // 2nd level //
    PhysicsRectangle platform2;
    platform2.setSize(Vector2f(900, 20));
    platform2.setCenter(Vector2f(500, 525));
    platform2.setStatic(true);
    world.AddPhysicsBody(platform2);

    // 3rd level //
    PhysicsRectangle platform3;
    platform3.setSize(Vector2f(900, 20));
    platform3.setCenter(Vector2f(500, 400));
    platform3.setStatic(true);
    world.AddPhysicsBody(platform3);

    // 4th level //
    PhysicsRectangle platform4;
    platform4.setSize(Vector2f(900, 20));
    platform4.setCenter(Vector2f(500, 275));
    platform4.setStatic(true);
    world.AddPhysicsBody(platform4);

    // top level //
    PhysicsRectangle platform5;
    platform5.setSize(Vector2f(700, 20));
    platform5.setCenter(Vector2f(400, 150));
    platform5.setStatic(true);
    world.AddPhysicsBody(platform5);

    // player state variables //
    bool onGround = true;
    bool onLadder = false;
    bool spaceWasDown = false;
    bool barrelJumpScored = false;
    bool paulineScored = false;
    
    // LADDERS //

    Texture ladderTex; // ladder texture
    LoadTex(ladderTex, "images/ladder.png");

    // ladder 1 //
    Sprite ladderSprite1;
    ladderSprite1.setTexture(ladderTex);
    ladderSprite1.setPosition(180, 520); // ladder position

    // ladder 2 //
    Sprite ladderSprite2;
    ladderSprite2.setTexture(ladderTex);
    ladderSprite2.setPosition(680, 395); // ladder position

    // ladder 3 //
    Sprite ladderSprite3;
    ladderSprite3.setTexture(ladderTex);
    ladderSprite3.setPosition(230, 270); // ladder position

    // ladder 4 //
    Sprite ladderSprite4;
    ladderSprite4.setTexture(ladderTex);
    ladderSprite4.setPosition(630, 145); // ladder position

    // BARRELS //

    Texture barrelTex; // barrel texture
    LoadTex(barrelTex, "images/barrel.png");
    PhysicsShapeList<PhysicsSprite> barrels; // list of barrels
    long barrelMS = 0; // time since last barrel spawned

    // GAME TIMER //

    Clock clock; // game clock
	Clock introClock; // title screen clock
    Time lastTime(clock.getElapsedTime()); // starting time variable
    Time currentTime(lastTime); // current time variable

    // COLLISION //

    player.mario.onCollision =
        [&](PhysicsBodyCollisionResult result)
        {
			if (result.object2 == platform1 || // if mario touches any of the platforms
                result.object2 == platform2 ||
                result.object2 == platform3 ||
                result.object2 == platform4 ||
                result.object2 == platform5)
            {
				onGround = true; // mario is on the ground

				player.jumping = false; // mario is not jumping

				Vector2f vel = player.mario.getVelocity(); // get mario's velocity

				if (vel.y > 0) // if mario is falling
                {
                    vel.y = 0;
                }

				player.mario.setVelocity(vel); // set mario's velocity to 0
            }
			if (result.object2 == pauline && !paulineScored) // if mario touches pauline and has not scored yet
            {
				player.score += 1000; // award 1000 points to player
				paulineScored = true; // pauline has been scored
				gameWon = true; // game is won
                Restart = true;
            }
        };

    // MAIN GAME //

    while (window.isOpen())
    {
        currentTime = clock.getElapsedTime(); // update current time
        Time deltaTime = currentTime - lastTime; // calculating time since last update
        long deltaMS = deltaTime.asMilliseconds(); // getting time in milliseconds
        if (deltaMS > 9) // if more than 9 milliseconds have passed since last update
        {
            lastTime = currentTime; // update last time to current time

            window.clear(Color::Black); // clear window with black color

			if (!gameStarted) // on start screen
            {
                float introTime =
                    introClock.getElapsedTime().asSeconds();

				Text titleText; // generate name of game 
                titleText.setFont(fnt);
                titleText.setCharacterSize(50);
                titleText.setFillColor(Color::Red);
                titleText.setString("DONKEY KONG REVISED");
                titleText.setPosition(215, 60);

				Text rulesTitle; // generate rules title
                rulesTitle.setFont(fnt);
                rulesTitle.setCharacterSize(30);
                rulesTitle.setString("RULES");
                rulesTitle.setPosition(435, 150);

				Text rule1; // generate rule 1
                rule1.setFont(fnt);
                rule1.setCharacterSize(25);
                rule1.setString("- Avoid barrels");
                rule1.setPosition(400, 220);

				Text rule2; // generate rule 2
                rule2.setFont(fnt);
                rule2.setCharacterSize(25);
                rule2.setString("- Climb ladders to reach Pauline");
                rule2.setPosition(305, 260);

				Text rule3; // generate rule 3
                rule3.setFont(fnt);
                rule3.setCharacterSize(25);
                rule3.setString("- Jump over barrels for bonus points");
                rule3.setPosition(277, 300);

				Text rule4; // generate rule 4
                rule4.setFont(fnt);
                rule4.setCharacterSize(25);
                rule4.setString("- Watch your stamina");
                rule4.setPosition(365, 340);

				Text rule5; // generate rule 5
                rule5.setFont(fnt);
                rule5.setCharacterSize(25);
                rule5.setString("- You have 3 lives");
                rule5.setPosition(385, 380);

				Text startText; // generate start game text
                startText.setFont(fnt);
                startText.setCharacterSize(30);
                startText.setFillColor(Color::Yellow);
                startText.setString("PRESS K TO START");
                startText.setPosition(360, 600);

                if (introTime > 0) // generate title text first
                    window.draw(titleText);

				if (introTime > 1) // then generate rules title after 1 second
                    window.draw(rulesTitle);

				if (introTime > 2) // then generate rule 1 after 2 seconds
                    window.draw(rule1);

				if (introTime > 3) // then generate rule 2 after 3 seconds
                    window.draw(rule2);

				if (introTime > 4) // then generate rule 3 after 4 seconds
                    window.draw(rule3);

				if (introTime > 5) // then generate rule 4 after 5 seconds
                    window.draw(rule4);

				if (introTime > 6) // then generate rule 5 after 6 seconds
                    window.draw(rule5);

				if (introTime > 7) // then generate start game text after 7 seconds
                {
					if (((int)(introTime * 2)) % 2 == 0) // blinking effect
                    {
                        window.draw(startText);
                    }
                }

				if (Keyboard::isKeyPressed(Keyboard::K)) // if K key is pressed
                {
                    gameStarted = true; // start the game
					barrelMS = 0; // and reset barrel spawn timer
                }

                window.display();

                continue;
            }

            onGround = false; // resets ground detection before physics updates
            world.UpdatePhysics(deltaMS); // and update the physics world
            onLadder = false; // reset onLadder to false

            float marioX = player.mario.getCenter().x; 
            float marioY = player.mario.getCenter().y;

            if (marioY < 107)
            {
                player.mario.setCenter(
                    Vector2f(
                        player.mario.getCenter().x,
                        107
                    )
                );
            }

            // ground platform detection//
            if (marioY >= 607)
            {
                onGround = true;
            }

            // platform 2 //
            if (marioY >= 510 && marioY <= 530)
            {
                onGround = true;
            }

            // platform 3 //
            if (marioY >= 385 && marioY <= 405)
            {
                onGround = true;
            }

            // platform 4 //
            if (marioY >= 260 && marioY <= 280)
            {
                onGround = true;
            }

            // platform 5 //
            if (marioY >= 135 && marioY <= 155)
            {
                onGround = true;
            }

            // ladder detection //

            // ladder 1 //
            if (marioX > 160 &&
                marioX < 240 &&
                marioY > 510 &&
                marioY < 630)
            {
                onLadder = true;
            }

            // ladder 2 //
            if (marioX > 650 &&
                marioX < 750 &&
                marioY > 385 &&
                marioY < 500)
            {
                onLadder = true;
            }

            // ladder 3 //
            if (marioX > 200 &&
                marioX < 260 &&
                marioY > 260 &&
                marioY < 380)
            {
                onLadder = true;
            }

            // ladder 4 //
            if (marioX > 600 &&
                marioX < 660 &&
                marioY > 100 &&
                marioY < 250)
            {
                onLadder = true;
            }

            // mario movement //

            Vector2f velocity = player.mario.getVelocity(); 

			if (Keyboard::isKeyPressed(Keyboard::Left)) // if left arrow key is pressed
            {
				velocity.x = -MOVE_SPEED; // move mario left
            }
			else if (Keyboard::isKeyPressed(Keyboard::Right)) // if right arrow key is pressed
            {
				velocity.x = MOVE_SPEED; // move mario right
            }
            else
            {
				velocity.x = 0; // if no arrow key is pressed, mario stops moving
            }

            player.mario.setVelocity(velocity);

			if ((Keyboard::isKeyPressed(Keyboard::Left) || // walking sound effect if mario is moving left or right
                Keyboard::isKeyPressed(Keyboard::Right)) &&
                onGround)
            {
                if (!walkingSoundPlaying)
                {
                    walkSound.play();
                    walkingSoundPlaying = true;
                }
            }
            else
            {
                walkSound.stop();
                walkingSoundPlaying = false;
            }

            // fell off screen

			if (player.mario.getCenter().x < -50 || // if mario's position is to the left side of the screen
				player.mario.getCenter().x > 1050) // if mario's position is to the right side of the screen
            {
				player.lives--; // player loses a life

				player.mario.setCenter( // mario resets to starting position
                    Vector2f(115, 613)
                );

				if (player.lives <= 0) // if player has no lives left
                {
					gameOver = true; // game is over
					Restart = true; // and ask player if they want to restart
                }
            }

            // barrel spawning //

            barrelMS += deltaMS; // incrementing time since last barrel spawned
            if (barrelMS > BARREL_DELAY_MS) // if more than 5 seconds have passed since last barrel spawned
            {
                barrelMS = 0; // reset barrel spawn timer
                PhysicsSprite& barrel = barrels.Create(); // creates a new barrel
                barrel.setTexture(barrelTex); // sets barrel texture
                barrel.setCenter(Vector2f(725, 128)); // spawns near donkey kong
                barrel.setVelocity(Vector2f(BARREL_SPEED, 0)); 

               // barrel collision //

               barrel.onCollision =
                    [&](PhysicsBodyCollisionResult result) 
                    {
					    if (result.object2 == player.mario) // if barrel collides with mario
                        {
						    player.lives--; // decrementing player's lives
                            diedSound.play();

                            player.mario.setCenter(
								Vector2f(115, 613)); // reset mario's position to starting point

							if (player.lives <= 0) // if player has no lives left
                            {
								gameOver = true; // game is over
								Restart = true; // and ask player if they want to restart
                            }
                        }
                    };

                world.AddPhysicsBody(barrel); // and adds barrel to the physics world
            }

            for (PhysicsShape& barrel : barrels)
            {
                PhysicsSprite& b = (PhysicsSprite&)barrel;

                Vector2f pos = b.getCenter();

				if (player.jumping && !barrelJumpScored)
                {
                    float marioX = player.mario.getCenter().x; 

					if (abs(marioX - pos.x) < 100) // if mario is within 100 pixels of the barrel's x position
                    {
						player.score += 100; // award 100 points for jumping over a barrel

						barrelJumpScored = true; // prevent scoring multiple times for the same barrel
                    }
                }

				// top level -> platform 4 //
                if (pos.y < 200 && pos.x > 850)
                {
                    b.setCenter(Vector2f(850, 253));

                    b.setVelocity(Vector2f(-BARREL_SPEED, 0));
                }

				// platform 4 -> platform 3 // 
                if (pos.y > 200 &&
                    pos.y < 320 &&
                    pos.x < 250)
                {
                    b.setCenter(Vector2f(250, 378));

                    b.setVelocity(Vector2f(BARREL_SPEED, 0));
                }

				// platform 3 -> platform 2 //
                if (pos.y > 320 &&
                    pos.y < 450 &&
                    pos.x > 850)
                {
                    b.setCenter(Vector2f(850, 505));

                    b.setVelocity(Vector2f(-BARREL_SPEED, 0));
                }

				// platform 2 -> ground level //
                if (pos.y > 450 &&
                    pos.y < 600 &&
                    pos.x < 250)
                {
                    b.setCenter(Vector2f(250, 629));

                    b.setVelocity(Vector2f(BARREL_SPEED, 0));
                }

                // reset //
                if (pos.x > 1100 && pos.y > 600)
                {
                    b.setCenter(Vector2f(375, 120));

                    b.setVelocity(Vector2f(BARREL_SPEED, 0));
                }
            }

            // jumping //

			bool spaceDown = Keyboard::isKeyPressed(Keyboard::Space); // check if space key is pressed

            if (spaceDown && !spaceWasDown &&
                onGround &&
                player.stamina >= JUMP_COST)
            {
                jumpSound.play();
                barrelJumpScored = false;
                player.mario.setVelocity(
                    Vector2f(
                        player.mario.getVelocity().x,
                        JUMP_FORCE
                    )
                );

                player.stamina -= JUMP_COST;

                onGround = false;
                player.jumping = true;
            }

            player.climbing = false;

            spaceWasDown = spaceDown;

            // stamina regeneration //

            float deltaSeconds = deltaTime.asSeconds();
            if (!player.climbing)
            {
                if (player.stamina < MAX_STAMINA)
                {
                    player.stamina += STAMINA_REGEN * deltaSeconds;

                    if (player.stamina > MAX_STAMINA)
                    {
                        player.stamina = MAX_STAMINA;
                    }
                }
            }

            // climbing ladders //

            if (onLadder)
            {
                if (Keyboard::isKeyPressed(Keyboard::Up) &&
                    player.stamina > 0)
                {
                    player.mario.setCenter(
                        Vector2f(
                            player.mario.getCenter().x,
                            player.mario.getCenter().y - 2.0f
                        )
                    );

                    player.stamina -= CLIMB_COST * deltaSeconds;

                    player.climbing = true;
                }

                if (Keyboard::isKeyPressed(Keyboard::Down))
                {
                    player.mario.setCenter(
                        Vector2f(
                            player.mario.getCenter().x,
                            player.mario.getCenter().y + 2.0f
                        )
                    );

                    player.climbing = true;
                }

                if (player.stamina < 0)
                {
                    player.stamina = 0;
                }
            }

            // drawing // 
            // draw platforms
            window.draw(platform1);
            window.draw(platform2);
            window.draw(platform3);
            window.draw(platform4);
            window.draw(platform5);
            // draw ladders
            window.draw(ladderSprite1);
            window.draw(ladderSprite2);
            window.draw(ladderSprite3);
            window.draw(ladderSprite4);
            // draw characters
            window.draw((PhysicsSprite&)player.mario);
            window.draw((PhysicsSprite&)donkeyKong);
            window.draw((PhysicsSprite&)pauline);
            // draw barrels
            for (PhysicsShape& barrel : barrels)
            {
                window.draw((PhysicsSprite&)barrel);
            }

            // text display //

            Text livesText; // lives text
            livesText.setFont(fnt);
            livesText.setString(
                "Lives: " + // displaying number of lives
                to_string(player.lives));
            livesText.setPosition(10, 10); // setting position of lives text
            window.draw(livesText); // drawing lives text

            Text scoreText; // scoring text
            scoreText.setFont(fnt);
            scoreText.setString(
                "Score: " + // displaying score
                to_string(player.score));
            scoreText.setPosition(10, 40); // positioning score text
            window.draw(scoreText); // drawing score text

            Text staminaText; // stamina text
            staminaText.setFont(fnt);
            staminaText.setString(
                "Stamina: " + // displaying stamina
                to_string((int)player.stamina));
            staminaText.setPosition(10, 70); // positioning stamina text
            window.draw(staminaText); // drawing stamina text

            // player loses //

            if (gameOver) // if game is over
            {
                Text gameOverText;
                gameOverText.setFont(fnt);
                gameOverText.setCharacterSize(60);
                gameOverText.setString(
                    "GAME OVER"); // then display game over message
                gameOverText.setPosition( // in the middle of the screen
                    300,
                    300);
                window.draw(gameOverText);
				Text restartText; // give player option to restart game
				restartText.setFont(fnt);
                restartText.setCharacterSize(30);
                restartText.setString("Play Again? Y/N");
                restartText.setPosition(375, 435);
                window.draw(restartText);
            }

            // player wins //

            if (gameWon) // if player wins
            {
                Text winText;
                winText.setFont(fnt);
                winText.setCharacterSize(60);
                winText.setString(
                    "YOU WIN!"); // then display win message
                winText.setPosition( // in the middle of the screen
                    320,
                    300);
                window.draw(winText);
				Text restartText; // give player option to restart game
                restartText.setFont(fnt);
                restartText.setCharacterSize(30);
                restartText.setString("Play Again? Y/N");
                restartText.setPosition(375, 435);
                window.draw(restartText);
            }

            if (Restart)
            {
                if (Keyboard::isKeyPressed(Keyboard::Y))
                {
                    // reset game

                    player.lives = 3; // player has 3 lives again
					player.score = 0; // player score resets to 0
					player.stamina = MAX_STAMINA; // player stamina resets to max

                    gameOver = false;
                    gameWon = false;
                    Restart = false;
                    
					player.mario.setCenter( // mario resets to starting position
                        Vector2f(115, 613)
                    );

					for (PhysicsShape& barrel : barrels) // remove all barrels from the game
                    {
                        PhysicsSprite& b = (PhysicsSprite&)barrel;

                        b.setCenter(Vector2f(-500, -500));
                    }
                }

				if (Keyboard::isKeyPressed(Keyboard::N)) // if player does not want to restart
                {
					window.close(); // close the game window
                }
            }

            // show everything //

            window.display();

        } // ending deltaMS

    } // ending while

    return 0; // end of program

} // end of main
