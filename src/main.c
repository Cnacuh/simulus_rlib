/*
Raylib example file.
This is an example main file for a simple raylib project.
Use this as a starting point or replace it with your code.

by Jeffery Myers is marked with CC0 1.0. To view a copy of this license, visit https://creativecommons.org/publicdomain/zero/1.0/

*/

#include "raylib.h"
#include "resource_dir.h"	// utility header for SearchAndSetResourceDir
#include <stdio.h> 
#include <stdlib.h>
#include <math.h>

// macros
#define ARRAYLENGTH(array) (sizeof(array) / sizeof((array)[0]))

// global variables
const float player_height = 64;
const float player_width = 64;
const float platform_long_height = 32;
const float platform_long_width = 64;
const float platform_short_height = 32;
const float platform_short_width = 32;
const float wall_height = 64;
const float wall_width = 32;
float animation_temp = 0;
Rectangle player_rectangle;
Rectangle platform_rectangle;

typedef enum SpriteType
{
	PLAYER,
	PLATFORM_LONG,
	PLATFORM_SHORT,
	WALL
}SpriteType;

typedef struct Sprite
{
	SpriteType type;
	Texture2D texture;
	Rectangle source_rectangle;
	Rectangle destination_rectangle;
	Vector2 velocity;
	float texture_count;
	float texture_temp;
}Sprite;

typedef struct Player
{
	Sprite sprite;
	Rectangle collision;
	bool alive;
	bool moving;
	bool facing_right;
	bool on_ground;
	bool on_wall;
	bool crouched;
}Player;

typedef struct Platform
{
	Sprite sprite;
	Rectangle collision;
}Platform;

typedef struct Wall
{
	Platform platform;
	Sprite sprite;
	Rectangle collision;
}Wall;

typedef struct Obstacle
{
	union type
	{
		Platform platform;
		Wall wall;
	};
}Obstacle;

void PlayerMovement(Player* player)
{
	//player->moving = false;
	//player->sprite.velocity.x = 0;
	float speed = 300;
	float jump_speed = 700;
	float dash_speed = 2000;
	if (player->sprite.velocity.x > speed)
		player->sprite.velocity.x -= speed;
	else if (player->sprite.velocity.x < -speed)
		player->sprite.velocity.x += speed;
	else
	{
		player->moving = false;
		player->sprite.velocity.x = 0;
	}
	if (IsKeyDown(KEY_D))
	{
		if (player->sprite.velocity.x < speed)
			player->sprite.velocity.x = speed;
		player->facing_right = true;
		player->moving = true;
	}
	if (IsKeyDown(KEY_A))
	{
		if (player->sprite.velocity.x > -speed)
			player->sprite.velocity.x = -speed;
		player->facing_right = false;
		player->moving = true;
	}
	if (IsKeyPressed(KEY_SPACE))
		player->sprite.velocity.y = -jump_speed;
	if (IsKeyPressed(KEY_LEFT_SHIFT) && player->moving)
	{
		if (player->facing_right)
			player->sprite.velocity.x += dash_speed;
		else
			player->sprite.velocity.x -= dash_speed;
	}
	float old_height = player->sprite.destination_rectangle.height;
	if (IsKeyDown(KEY_LEFT_CONTROL))
		player->sprite.destination_rectangle.height = player_height / 2;
	else 
		player->sprite.destination_rectangle.height = player_height;
	float height_diff = old_height - player->sprite.destination_rectangle.height;
	player->sprite.destination_rectangle.y += height_diff;
}

void ApplyGravity(Sprite* sprite, double delta_time)
{
	float gravity = 3000;
	sprite->velocity.y += gravity * delta_time;
	if (sprite->velocity.y >= gravity)
	{
		sprite->velocity.y = gravity;
	}
}

void ApplyVelocityX(Sprite* sprite, double delta_time)
{
	sprite->destination_rectangle.x += sprite->velocity.x * delta_time;
}

void ApplyVelocityY(Sprite* sprite, double delta_time)
{
	sprite->destination_rectangle.y += sprite->velocity.y * delta_time;
}

/* OLD
void CheckPlayerCollisionX(Sprite* player, Sprite* platform)
{
	if (CheckCollisionRecs(player->destination_rectangle, platform->destination_rectangle))
	{
		if (player->destination_rectangle.x > platform->destination_rectangle.x)
			player->destination_rectangle.x = platform->destination_rectangle.x + platform->destination_rectangle.width;
		else
			player->destination_rectangle.x = platform->destination_rectangle.x - player->destination_rectangle.width;

	}
}

void CheckPlayerCollisionY(Sprite* player, Sprite* platform)
{
	if (CheckCollisionRecs(player->destination_rectangle, platform->destination_rectangle))
	{
		if (player->destination_rectangle.y > platform->destination_rectangle.y)
			player->destination_rectangle.y = platform->destination_rectangle.y + platform->destination_rectangle.height;
		else
			player->destination_rectangle.y = platform->destination_rectangle.y - player->destination_rectangle.height;

	}
}
*/

void UpdatePlayerCollision(Player* player)
{
	player->collision.x = player->sprite.destination_rectangle.x + 16;
	player->collision.y = player->sprite.destination_rectangle.y;
	player->collision.width = player->sprite.destination_rectangle.width - 32;
	player->collision.height = player->sprite.destination_rectangle.height;
}

void UpdatePlatformCollision(Platform* platform)
{
	platform->collision.x = platform->sprite.destination_rectangle.x + 8;
	platform->collision.y = platform->sprite.destination_rectangle.y + 16;
	platform->collision.width = platform->sprite.destination_rectangle.width - 16;
	platform->collision.height = platform->sprite.destination_rectangle.height - 32;
}

void CheckPlayerCollisionX(Player* player, Platform* platform)
{
	UpdatePlayerCollision(player);
	UpdatePlatformCollision(platform);
	if (CheckCollisionRecs(player->collision, platform->collision))
	{
		if (player->sprite.velocity.x < 0) // od desno
			player->sprite.destination_rectangle.x = platform->collision.x + platform->collision.width - 16;
		else if (player->sprite.velocity.x > 0) // od levo
			player->sprite.destination_rectangle.x = platform->collision.x - player->collision.width - 16;
		player->sprite.velocity.x = 0;
	}
}

void CheckPlayerCollisionY(Player* player, Platform* platform)
{
	UpdatePlayerCollision(player);
	UpdatePlatformCollision(platform);
	if (CheckCollisionRecs(player->collision, platform->collision))
	{
		if (player->sprite.velocity.y < 0) // od dole
			player->sprite.destination_rectangle.y = platform->collision.y + platform->collision.height;
		else if (player->sprite.velocity.y > 0) // od gore
			player->sprite.destination_rectangle.y = platform->collision.y - player->collision.height;
		player->sprite.velocity.y = 0;
	}
}

void Animation(Sprite* sprite, float animation_count, float fps, float delta_time)
{
	sprite->texture_temp += fabsf(sprite->source_rectangle.width) * fps * delta_time;
	if (sprite->texture_temp >= fabsf(sprite->source_rectangle.width))
	{
		sprite->texture_count += fabsf(sprite->source_rectangle.width);
		sprite->texture_temp = 0;
	}
	if (sprite->texture_count >= fabsf(sprite->source_rectangle.width) * animation_count)
	{
		sprite->texture_count = 0;
	}
}

Sprite InitSprite(SpriteType type, Texture2D texture, float x, float y)
{
	if (type == PLAYER)
	{
		return (Sprite)
		{
			PLAYER,
			texture,
			(Rectangle) { 0, 0, player_width, player_height},
			(Rectangle) { x, y, player_width, player_height},
			(Vector2) {	0, 0 },
			0,
			0
		};
	}
	else if (type == PLATFORM_LONG)
	{
		return (Sprite)
		{
			PLATFORM_LONG,
			texture,
			(Rectangle) { 0, 0, platform_long_width, platform_long_height },
			(Rectangle) { x, y, platform_long_width * 2, platform_long_height * 2 },
			(Vector2) { 0, 0 },
			0
		};
	}
	else if (type == PLATFORM_SHORT)
	{
		return (Sprite)
		{
			PLATFORM_SHORT,
			texture,
			(Rectangle) { 0, 0, platform_short_width, platform_short_height },
			(Rectangle) { x, y, platform_short_width * 2, platform_short_height * 2 },
			(Vector2) { 0, 0 },
			0
		};
	}
	else if (type == WALL)
	{
		return (Sprite)
		{
			WALL,
			texture, 
			(Rectangle) { 0, 0, wall_width, wall_height },
			(Rectangle) { x, y, wall_width * 2, wall_height * 2 },
			(Vector2) { 0, 0 },
			0
		};
	}
}

Platform InitPlatform1(SpriteType type, Texture2D texture, float x, float y)
{
	Platform platform = (Platform)
	{
		InitSprite(type, texture, x, y),
		(Rectangle) { 0, 0, 0, 0 },
	};
	platform.collision.x = platform.sprite.destination_rectangle.x + 8;
	platform.collision.y = platform.sprite.destination_rectangle.y + 8;
	platform.collision.width = platform.sprite.destination_rectangle.width - 16;
	platform.collision.height = platform.sprite.destination_rectangle.height - 16;
	return platform;
}

Wall InitWall(Texture2D texture, Texture2D texture_platform, float x, float y)
{
	Wall wall = (Wall)
	{
		InitPlatform1(PLATFORM_LONG, texture_platform, x, y),
		InitSprite(WALL,texture, x + 32, y + 64),
		(Rectangle) { 0, 0, 0, 0 }
	};
	wall.collision.x = wall.sprite.destination_rectangle.x + 8;
	wall.collision.y = wall.sprite.destination_rectangle.y;
	wall.collision.width = wall.sprite.destination_rectangle.width - 16;
	wall.collision.height = wall.sprite.destination_rectangle.height;
	return wall;
}

/* Matematicke operacije sa vektorima (sve vec postoji, za dzabe sam pravio)
Vector2 mathVector2(char operation, Vector2 vector_a, Vector2 vector_b)
{
	if (operation == '+')
		return (Vector2) { vector_a.x + vector_b.x, vector_a.y + vector_b.y };
	else if (operation == '-')
		return (Vector2) { vector_a.x - vector_b.x, vector_a.y - vector_b.y };
	else if (operation == '*')
		return (Vector2) { vector_a.x * vector_b.x, vector_a.y * vector_b.y };
	else if (operation == '/')
		return (Vector2) { vector_a.x / vector_b.x, vector_a.y / vector_b.y };
	else
		return vector_a;
}*/

int main()
{
	// Tell the window to use vsync and work on high DPI displays
	SetConfigFlags(FLAG_VSYNC_HINT | FLAG_WINDOW_HIGHDPI);

	// Create the window and OpenGL context
	const int screenwidth = 1600;
	const int screenheight = 900;
	InitWindow(screenwidth, screenheight, "SIMULUS");

	// Utility function from resource_dir.h to find the resources folder and set it as the current working directory so we can load from it
	SearchAndSetResourceDir("resources");

	// FPS proba
	//int fps = 30;
	//void SetTargetFPS(fps);

	// Load a texture from the resources directory
	Texture2D texture_background = LoadTexture("Background.png");
	Texture2D texture_player_idle = LoadTexture("Sima.png");
	Texture2D texture_player_run = LoadTexture("Sima-Run.png");
	Texture2D texture_platform_long = LoadTexture("Platform-Long.png");
	Texture2D texture_platform_short = LoadTexture("Platform-Short.png");
	Texture2D texture_wall = LoadTexture("Wall.png");

	// Variables
	double delta_time = GetFrameTime();
	//double player_animation_timer = GetTime();
	//double platform_animation_timer = GetTime();
	double time_elapsed = GetTime();
	int fps = GetFPS();
	char fps_text[10];
	sprintf(fps_text, "%d", fps);

	// Player variables
	int player_x = 400;
	int player_y = 200;
	float player_texture_count = 0;
	Player player = (Player)
	{
		InitSprite(PLAYER, texture_player_idle, player_x, player_y),
		(Rectangle) { player_x, player_y, player_width, player_height },
		true,
		false,
		true,
		false,
		false,
		false
	};

	// Platform/Level variables
	Platform platform = InitPlatform1(PLATFORM_LONG, texture_platform_long, 400, 300);
	Platform platform2 = InitPlatform1(PLATFORM_SHORT, texture_platform_short, 600, 300);
	Platform platform3 = InitPlatform1(WALL, texture_wall, 332, 234);
	Platform platform4 = InitPlatform1(WALL, texture_wall, 700, 234);
	Platform platforms[] = {platform, platform2, platform3, platform4};

	// Camera variables
	Camera2D camera = { 0 };
	camera.target = (Vector2) { player_x + player_width / 2, player_y + player_height / 2 };
	camera.offset = (Vector2){ screenwidth / 2, screenheight / 2 };
	camera.rotation = 0;
	camera.zoom = 2;

	//bool player_facing_right = true;
	//bool player_moving = false;
	//Texture player_texture = texture_player_idle;
	//Rectangle source_player = { player_texture_count, 0, player_height, player_width }; // treca stvar u minus ako hoces suprotnu stranu
	//Rectangle destination_player;

	// game loop
	while (!WindowShouldClose())		// run the loop until the user presses ESCAPE or presses the Close button on the window
	{
		// Time/FPS
		delta_time = GetFrameTime();
		time_elapsed = GetTime();
		fps = GetFPS();
		sprintf(fps_text, "%d", fps);

		// Player movement (PROBAVAM DOSTA COLLISIONA ZA SAD DOK SE NE ZAVRSI MOVEMENT)
		PlayerMovement(&player);
		ApplyGravity(&player.sprite, delta_time);
		ApplyVelocityX(&player.sprite, delta_time);
		for (int i = 0; i < ARRAYLENGTH(platforms); i++)
			CheckPlayerCollisionX(&player, &platforms[i]);
		ApplyVelocityY(&player.sprite, delta_time);
		for (int i = 0; i < ARRAYLENGTH(platforms); i++)
			CheckPlayerCollisionY(&player, &platforms[i]);

		//CheckPlayerCollisionX(&player, (Rectangle) { 300, 300, 640, 32 });	//PROBA
		//CheckPlayerCollisionX(&player, (Rectangle) { 268, 236, 32, 64 });	//PROBA
		//CheckPlayerCollisionX(&player, (Rectangle) { 940, 236, 32, 64 });	//PROBA
		//CheckPlayerCollisionY(&player, (Rectangle) { 300, 300, 640, 32 });	//PROBA
		//CheckPlayerCollisionY(&player, (Rectangle) { 268, 236, 32, 64 });	//PROBA
		//CheckPlayerCollisionY(&player, (Rectangle) { 940, 236, 32, 64 });	//PROBA

		// player animations (Idle/Run)
		if (player.moving)
		{
			player.sprite.texture = texture_player_run;
			Animation(&player.sprite, 12, 15, delta_time);
		}
		else
		{
			player.sprite.texture = texture_player_idle;
			Animation(&player.sprite, 3, 3, delta_time);
		}
		// facing left/right (ovo je zapravo animacija deo)
		if (player.facing_right)
			player.sprite.source_rectangle = (Rectangle){ player.sprite.texture_count, 0, player_width, player_height };
		else
			player.sprite.source_rectangle = (Rectangle){ player.sprite.texture_count, 0, -player_width, player_height };


		// platform animations
		for (int i = 0; i < ARRAYLENGTH(platforms); i++)
		{
			Animation(&platforms[i], 3, 1.5, delta_time);
			platforms[i].sprite.source_rectangle = (Rectangle){ platforms[i].sprite.texture_count, 0, platforms[i].sprite.source_rectangle.width, platforms[i].sprite.source_rectangle.height };
		}

		// Camera
		camera.target = (Vector2) { player.sprite.destination_rectangle.x + player.sprite.destination_rectangle.width / 2 + 50, player.sprite.destination_rectangle.y + player.sprite.destination_rectangle.height / 2};

		/*
		// Gravity (OLD)
		player_y += 2;

		// Player movement (OLD)
		if (IsKeyDown(KEY_D))
		{
			player_x += 2;
			player.facing_right = true;
			player.moving = true;
		}
		else if (IsKeyDown(KEY_A))
		{
			player_x -= 2;
			player.facing_right = false;
			player.moving = true;
		}
		else 
		{
			player.moving = false;
		}
		if (IsKeyPressed(KEY_SPACE))
		{
			player_y -= 50;
		}
		player.destination_player = (Rectangle){ player_x, player_y, player_height, player_width };
		
		// Idle/Run animations (OLD)
		if (!player_moving)
		{
			player_texture = texture_player_idle;
			if (time_elapsed >= idle_timer + 0.3)
			{
				idle_timer = time_elapsed;
				player_texture_count += player_width;
				if (player_texture_count > 64 * 3)
					player_texture_count = 0;
			}
		}
		else {
			player_texture = texture_player_run;
			if (time_elapsed >= idle_timer + 0.05)
			{
				idle_timer = time_elapsed;
				player_texture_count += player_width;
				if (player_texture_count > 64 * 12)
					player_texture_count = 0;
			}
		}
		*/
		// PLAYER INFO
		if (IsKeyPressed(KEY_I))
		{
			printf("p width: %0f", player.sprite.destination_rectangle.width);
			printf("\n");
			printf("p height: %0f", player.sprite.destination_rectangle.height);
			printf("\n");
			printf("p x: %0f", player.sprite.destination_rectangle.x);
			printf("\n");
			printf("p y: %0f", player.sprite.destination_rectangle.y);
			printf("\n");
		}
		// drawing
		BeginDrawing();

		// Setup the back buffer for drawing (clear color and depth buffers)
		ClearBackground(RAYWHITE);
		
		// Background
		DrawTextureEx(texture_background, (Vector2) {0, 0}, 0, 2.5, WHITE);

		// Camera
		BeginMode2D(camera);
		
			// draw level (PROBA TRENUTNO)
			for (int i = 0; i < ARRAYLENGTH(platforms); i++)
				DrawTexturePro(platforms[i].sprite.texture, platforms[i].sprite.source_rectangle, platforms[i].sprite.destination_rectangle, (Vector2) { 0, 0 }, 0, WHITE);
			
			/*
			float temp = 300;
			for (int i = 0; i < 10; i++)
			{
				DrawTexturePro(texture_platform_long, (Rectangle) { 0, 0, 64, 32 }, (Rectangle) { temp, 300, 64, 32 }, (Vector2) { 0, 0 }, 0, WHITE);
				temp += 64;
			}
			temp = 300;
			DrawTexturePro(texture_platform_long, (Rectangle) { 0, 0, 64, -32 }, (Rectangle) { 268, 300, 64, 32 }, (Vector2) { 0, 0 }, -90, WHITE);
			DrawTexturePro(texture_platform_long, (Rectangle) { 0, 0, 64, 32 }, (Rectangle) { 940, 300, 64, 32 }, (Vector2) { 0, 0 }, 270, WHITE);
			*/
			
			//DrawRectangleRec((Rectangle) { 500, 230, 64, 32 }, RED);

			// draw player
			DrawTexturePro(player.sprite.texture, player.sprite.source_rectangle, player.sprite.destination_rectangle, (Vector2) { 0, 0 }, 0, WHITE); // (texture, source(koji deo pnga da draw), destination(gde da ga draw u igri), origin(gde je tacka oko koje se rotira(relativno na gde se on nalazi), rotacija, boja(WHITE-default(ne menja nista)))

		EndMode2D();

		// FPS
		DrawText(fps_text, 0, 0, 50, RED);
		
		// end the frame and get ready for the next one  (display frame, poll input, etc...)
		EndDrawing();
	}

	// cleanup
	// unload our texture so it can be cleaned up
	UnloadTexture(texture_background);
	UnloadTexture(texture_player_idle);
	UnloadTexture(texture_player_run);
	UnloadTexture(texture_platform_long);
	UnloadTexture(texture_platform_short);
	UnloadTexture(texture_wall);

	// destroy the window and cleanup the OpenGL context
	CloseWindow();
	return 0;
}
