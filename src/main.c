/*
Raylib example file.
This is an example main file for a simple raylib project.
Use this as a starting point or replace it with your code.

by Jeffery Myers is marked with CC0 1.0. To view a copy of this license, visit https://creativecommons.org/publicdomain/zero/1.0/

*/

#include "raylib.h"

#include "resource_dir.h"	// utility header for SearchAndSetResourceDir

typedef struct Sprite
{
	Texture2D texture;
	Rectangle source_rectangle;
	Rectangle destination_rectangle;
	bool moving;
	bool facing_right;
	bool on_ground;
	bool on_wall;
	Vector2 velocity;
	float texture_count;
}Sprite;

void PlayerMovement(Sprite* player)
{
	player->moving = false;
	player->velocity.x = 0;
	/* POKUSAJ MOMENTUMA
	if (player->velocity.x > 0)
		player->velocity.x -= 1;
	else if (player->velocity.x < 0)
		player->velocity.x += 1;
	*/
	if (IsKeyDown(KEY_D))
	{
		player->velocity.x = 2.5;
		player->facing_right = true;
		player->moving = true;
	}
	if (IsKeyDown(KEY_A))
	{
		player->velocity.x = -2.5;
		player->facing_right = false;
		player->moving = true;
	}
	if (IsKeyPressed(KEY_SPACE))
		player->velocity.y = -10;
	float old_height = player->destination_rectangle.height;
	if (IsKeyDown(KEY_LEFT_CONTROL))
		player->destination_rectangle.height = 32;
	else 
		player->destination_rectangle.height = 64;	
	float height_diff = old_height - player->destination_rectangle.height;
	player->destination_rectangle.y += height_diff;
}

void ApplyGravity(Sprite* sprite)
{
	sprite->velocity.y += 0.5;
	if (sprite->velocity.y >= 5)
	{
		sprite->velocity.y = 5;
	}
}

void ApplyVelocityX(Sprite* sprite)
{
	sprite->destination_rectangle.x += sprite->velocity.x;
}

void ApplyVelocityY(Sprite* sprite)
{
	sprite->destination_rectangle.y += sprite->velocity.y;
}

void CheckPlayerCollisionX(Sprite* player, Rectangle rec)
{
	if (CheckCollisionRecs(player->destination_rectangle, rec))
	{
		if (player->destination_rectangle.x > rec.x)
			player->destination_rectangle.x = rec.x + rec.width;
		else
			player->destination_rectangle.x = rec.x - player->destination_rectangle.width;

	}
}

void CheckPlayerCollisionY(Sprite* player, Rectangle rec)
{
	if (CheckCollisionRecs(player->destination_rectangle, rec))
	{
		if (player->destination_rectangle.y > rec.y) 
			player->destination_rectangle.y = rec.y + rec.height;
		else
			player->destination_rectangle.y = rec.y - player->destination_rectangle.height;

	}
}

void Animation(Sprite* sprite, float animation_count)
{
	sprite->texture_count += sprite->destination_rectangle.width;
	if (sprite->texture_count > sprite->destination_rectangle.width * animation_count)
		sprite->texture_count = 0;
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

int main ()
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
	Texture2D texture_player_idle = LoadTexture("Sima.png");
	Texture2D texture_player_run = LoadTexture("Sima-Run.png");
	Texture2D texture_platform_long = LoadTexture("Platform-Long.png");
	
	// Variables
	double animation_timer = GetTime();
	double time_elapsed = GetTime();

	// Player variables
	int player_x = 400;
	int player_y = 200;
	float player_height = 64;
	float player_width = 64;
	float player_texture_count = 0;
	Sprite player = (Sprite)
	{
		texture_player_idle,
		(Rectangle) { player_texture_count, 0, player_width, player_height },
		(Rectangle) { player_x, player_y, player_width, player_height },
		false,
		true,
		false,
		false,
		(Vector2) {	0, 0 },
		0
	};

	// Platform/Level variables
	float platform_long_height = 32;
	float platform_long_width = 64;
	Sprite platform = (Sprite)
	{
		texture_platform_long,
		(Rectangle) { 0, 0, platform_long_width, platform_long_height},
		(Rectangle) { 500, 230, platform_long_width, platform_long_height },
		false,
		true,
		false,
		false,
		(Vector2) { 0,0 },
		0
	};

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
		// Time
		time_elapsed = GetTime();

		// Player movement (PROBAVAM DOSTA COLLISIONA ZA SAD DOK SE NE ZAVRSI MOVEMENT)
		PlayerMovement(&player);
		ApplyGravity(&player);
		ApplyVelocityX(&player);
		CheckPlayerCollisionX(&player, (Rectangle) { 300, 300, 640, 32 });	//PROBA
		CheckPlayerCollisionX(&player, (Rectangle) { 268, 236, 32, 64 });	//PROBA
		CheckPlayerCollisionX(&player, (Rectangle) { 940, 236, 32, 64 });	//PROBA
		CheckPlayerCollisionX(&player, platform.destination_rectangle);
		ApplyVelocityY(&player);
		CheckPlayerCollisionY(&player, (Rectangle) { 300, 300, 640, 32 });	//PROBA
		CheckPlayerCollisionY(&player, (Rectangle) { 268, 236, 32, 64 });	//PROBA
		CheckPlayerCollisionY(&player, (Rectangle) { 940, 236, 32, 64 });	//PROBA
		CheckPlayerCollisionY(&player, platform.destination_rectangle);

		// Animations (Idle/Run)
		if (player.moving)
		{
			player.texture = texture_player_run;
			if (time_elapsed >= animation_timer + 0.05)
			{
				animation_timer = time_elapsed;
				Animation(&player, 12);
			}
		}
		else
		{
			player.texture = texture_player_idle;
			if (time_elapsed >= animation_timer + 0.3)
			{
				animation_timer = time_elapsed;
				Animation(&player, 3);
			}
		}

		// Facing left/right
		if (player.facing_right)
			player.source_rectangle = (Rectangle){ player.texture_count, 0, player_width, player_height };
		else
			player.source_rectangle = (Rectangle){ player.texture_count, 0, -player_width, player_height };


		// Camera
		camera.target = (Vector2) { player.destination_rectangle.x + player.destination_rectangle.width / 2 + 50, player.destination_rectangle.y + player.destination_rectangle.height / 2};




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

		// drawing
		BeginDrawing();

		// Setup the back buffer for drawing (clear color and depth buffers)
		ClearBackground(RAYWHITE);
		
		// Camera
		BeginMode2D(camera);
		
			// draw level (PROBA TRENUTNO)
			DrawTexturePro(platform.texture, platform.source_rectangle, platform.destination_rectangle, (Vector2) { 0, 0 }, 0, WHITE);
			float temp = 300;
			for (int i = 0; i < 10; i++)
			{
				DrawTexturePro(texture_platform_long, (Rectangle) { 0, 0, 64, 32 }, (Rectangle) { temp, 300, 64, 32 }, (Vector2) { 0, 0 }, 0, WHITE);
				temp += 64;
			}
			temp = 300;
			DrawTexturePro(texture_platform_long, (Rectangle) { 0, 0, 64, -32 }, (Rectangle) { 268, 300, 64, 32 }, (Vector2) { 0, 0 }, -90, WHITE);
			DrawTexturePro(texture_platform_long, (Rectangle) { 0, 0, 64, 32 }, (Rectangle) { 940, 300, 64, 32 }, (Vector2) { 0, 0 }, 270, WHITE);
			//DrawRectangleRec((Rectangle) { 500, 230, 64, 32 }, RED);

			// draw player
			DrawTexturePro(player.texture, player.source_rectangle, player.destination_rectangle, (Vector2) { 0, 0 }, 0, WHITE); // (texture, source(koji deo pnga da draw), destination(gde da ga draw u igri), origin(gde je tacka oko koje se rotira(relativno na gde se on nalazi), rotacija, boja(WHITE-default(ne menja nista)))

		EndMode2D();

		// draw some text using the default font
		// DrawText("OVO JE SIMA:", 200,200,20,WHITE);
		
		// end the frame and get ready for the next one  (display frame, poll input, etc...)
		EndDrawing();
	}

	// cleanup
	// unload our texture so it can be cleaned up
	UnloadTexture(texture_player_idle);
	UnloadTexture(texture_player_run);
	UnloadTexture(texture_platform_long);

	// destroy the window and cleanup the OpenGL context
	CloseWindow();
	return 0;
}
