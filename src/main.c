/*
Raylib example file.
This is an example main file for a simple raylib project.
Use this as a starting point or replace it with your code.

by Jeffery Myers is marked with CC0 1.0. To view a copy of this license, visit https://creativecommons.org/publicdomain/zero/1.0/

*/

#include "raylib.h"

#include "resource_dir.h"	// utility header for SearchAndSetResourceDir

int main ()
{	
	// Tell the window to use vsync and work on high DPI displays
	SetConfigFlags(FLAG_VSYNC_HINT | FLAG_WINDOW_HIGHDPI);

	// Create the window and OpenGL context
	InitWindow(1600, 900, "SIMULUS");

	// Utility function from resource_dir.h to find the resources folder and set it as the current working directory so we can load from it
	SearchAndSetResourceDir("resources");

	// Load a texture from the resources directory
	Texture texture_player_idle = LoadTexture("Sima.png");
	Texture texture_player_run = LoadTexture("Sima-Run.png");
	
	// Variables
	double idle_timer = GetTime();
	double time_elapsed = GetTime();

	// Player variables
	int player_x = 400;
	int player_y = 200;
	float player_height = 64;
	float player_width = 64;
	float player_texture_count = 0;
	bool player_facing_right = true;
	bool player_moving = false;
	Texture player_texture = texture_player_idle;
	Rectangle source_player = { player_texture_count, 0, player_height, player_width }; // treca stvar u minus ako hoces suprotnu stranu
	Rectangle destination_player;

	// game loop
	while (!WindowShouldClose())		// run the loop until the user presses ESCAPE or presses the Close button on the window
	{
		// Time
		time_elapsed = GetTime();

		// Player movement
		if (IsKeyDown(KEY_D))
		{
			player_x += 2;
			player_facing_right = true;
			player_moving = true;
		}
		else if (IsKeyDown(KEY_A))
		{
			player_x -= 2;
			player_facing_right = false;
			player_moving = true;
		}
		else 
		{
			player_moving = false;
		}
		destination_player = (Rectangle){ player_x, player_y, player_height, player_width };
		
		// Idle/Run animations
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
		// Facing left/right
		if (player_facing_right)
			source_player = (Rectangle){ player_texture_count, 0, player_height, player_width };
		else
			source_player = (Rectangle){ player_texture_count, 0, -player_height, player_width };

		// drawing
		BeginDrawing();

		// Setup the back buffer for drawing (clear color and depth buffers)
		ClearBackground(BLACK);

		// draw some text using the default font
		DrawText("OVO JE SIMA:", 200,200,20,WHITE);

		// draw our texture to the screen
		DrawTexturePro(player_texture, source_player, destination_player, (Vector2) { 32, 32 }, 0, WHITE); // (texture, source(koji deo pnga da draw), destination(gde da ga draw u igri), origin(gde je tacka oko koje se rotira(relativno na gde se on nalazi), rotacija, boja(WHITE-default(ne menja nista)))
		
		// end the frame and get ready for the next one  (display frame, poll input, etc...)
		EndDrawing();
	}

	// cleanup
	// unload our texture so it can be cleaned up
	UnloadTexture(player_texture);

	// destroy the window and cleanup the OpenGL context
	CloseWindow();
	return 0;
}
