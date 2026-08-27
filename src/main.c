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
	// Player movement variables
	int x = 400;
	int y = 232;
		
	// Tell the window to use vsync and work on high DPI displays
	SetConfigFlags(FLAG_VSYNC_HINT | FLAG_WINDOW_HIGHDPI);

	// Create the window and OpenGL context
	InitWindow(1600, 900, "SIMULUS");

	// Utility function from resource_dir.h to find the resources folder and set it as the current working directory so we can load from it
	SearchAndSetResourceDir("resources");

	// Load a texture from the resources directory
	Texture texturePlayer = LoadTexture("Sima.png");
	Rectangle sourcePlayer = { 0, 0, 64, 64 };
	Rectangle destinationPlayer = { x, y, 64, 64 };

	// game loop
	while (!WindowShouldClose())		// run the loop until the user presses ESCAPE or presses the Close button on the window
	{
		// Player movement
		if (IsKeyDown(KEY_D))
		{
			x += 2;
		}
		if (IsKeyDown(KEY_A))
		{
			x -= 2;
		}
		destinationPlayer = (Rectangle){ x, y, 64, 64 };
		
		// drawing
		BeginDrawing();

		// Setup the back buffer for drawing (clear color and depth buffers)
		ClearBackground(BLACK);

		// draw some text using the default font
		DrawText("OVO JE SIMA:", 200,200,20,WHITE);

		// draw our texture to the screen
		DrawTexturePro(texturePlayer, sourcePlayer, destinationPlayer, (Vector2) { 32, 64 }, 0, WHITE); // (texture, source(koji deo pnga da draw), destination(gde da ga draw u igri), origin(gde je tacka oko koje se rotira(relativno na gde se on nalazi), rotacija, boja(WHITE-default(ne menja nista)))
		
		// end the frame and get ready for the next one  (display frame, poll input, etc...)
		EndDrawing();
	}

	// cleanup
	// unload our texture so it can be cleaned up
	UnloadTexture(texturePlayer);

	// destroy the window and cleanup the OpenGL context
	CloseWindow();
	return 0;
}
