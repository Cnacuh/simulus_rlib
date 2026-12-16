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
#include <time.h>

// macros
#define ARRAYLENGTH(array) (sizeof(array) / sizeof((array)[0]))
#define MAX_LEVELS 1000
#define MAX_TEXT 1000

// global variables
const float PLAYER_HEIGHT = 64;
const float PLAYER_WIDTH = 64;
const float PLATFORM_LONG_HEIGHT = 32;
const float PLATFORM_LONG_WIDTH = 64;
const float PLATFORM_SHORT_HEIGHT = 32;
const float PLATFORM_SHORT_WIDTH = 32;
const float WALL_HEIGHT = 64;
const float WALL_WIDTH = 32;
const float SPIKE_HEIGHT = 32;
const float SPIKE_WIDTH = 32;
const float CRYSTAL_HEIGHT = 64;
const float CRYSTAL_WIDTH = 64;
const float BUTTON_HEIGHT = 64;
const float BUTTON_WIDTH = 64;
const float LASER_HEIGHT = 64;
const float LASER_WIDTH = 64;
const float MAX_DELTA_TIME = 0.05;
const float DEAD_Y_ZONE = 500;
const int MAX_JUMPS = 2;
const float GAP_BIG = 160;
const float GAP_SMALL = 96;

typedef enum SpriteType
{
	PLAYER,
	PLATFORM_LONG,
	PLATFORM_SHORT,
	WALL,
	SPIKE,
	CRYSTAL,
	BUTTON,
	LASER
}SpriteType;

typedef enum GameState
{
	MAIN_MENU,
	PAUSE_MENU,
	GAMEOVER_MENU,
	GAME_ACTIVE,
	GAME_WAITING
}GameState;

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
	bool dashing;
	int jumps;
	int dashes;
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

typedef struct Circle
{
	Vector2 center;
	float radius;
}Circle;

typedef struct Spike
{
	bool single;
	Platform platform;
	Sprite sprite[2];
	Circle collision[2];
}Spike;

typedef struct Crystal
{
	bool active;
	Sprite sprite;
	Rectangle collision;
}Crystal;

typedef struct Button
{
	Platform platform;
	Sprite sprite;
	Rectangle collision;
}Button;

typedef struct Obstacle
{
	SpriteType type;
	union
	{
		Platform platform;
		Wall wall;
		Spike spike;
		Button button;
	};
}Obstacle;

typedef struct Laser
{
	bool active;
	Sprite sprite;
	Rectangle collision;
}Laser;

typedef struct MenuButton
{
	Rectangle rec;
	const char* text;
}MenuButton;

void PlayerMovement(Player* player, double delta_time, Sound audio_jump, Sound audio_dash, Sound audio_run)
{
	//player->moving = false;
	//player->sprite.velocity.x = 0;
	float speed = 300;
	float friction = 10000;
	float jump_speed = 700;
	float dash_speed = 1500;
	if (player->sprite.velocity.x > speed)
	{
		player->sprite.velocity.x -= friction * delta_time;
	}
	else if (player->sprite.velocity.x < -speed)
	{
		player->sprite.velocity.x += friction * delta_time;
	}
	else
	{
		player->dashing = false;
		player->moving = false;
		player->sprite.velocity.x = 0;
	}
	if (player->dashing)
	{
		player->sprite.velocity.y = 0;
		return;
	}
	if (IsKeyDown(KEY_D))
	{
		if (player->sprite.velocity.x < speed)
			player->sprite.velocity.x = speed;
		player->facing_right = true;
		player->moving = true;
		if (!IsSoundPlaying(audio_run))
			PlaySound(audio_run);
	}
	if (IsKeyDown(KEY_A))
	{
		if (player->sprite.velocity.x > -speed)
			player->sprite.velocity.x = -speed;
		player->facing_right = false;
		player->moving = true;
		
	}
	if (player->on_ground)
	{
		player->jumps = MAX_JUMPS;
		if (player->moving)
		{
			if (!IsSoundPlaying(audio_run))
				PlaySound(audio_run);
		}
	}
		
	if (IsKeyPressed(KEY_SPACE) && player->jumps > 0)
	{
		player->jumps--;
		player->sprite.velocity.y = -jump_speed;
		player->on_ground = false;
		PlaySound(audio_jump);
	}
	if (IsKeyPressed(KEY_LEFT_SHIFT) && player->dashes > 0)
	{
		player->dashes--;
		player->dashing = true;
		if (player->facing_right)
			player->sprite.velocity.x = dash_speed;
		else
			player->sprite.velocity.x = -dash_speed;
		PlaySound(audio_dash);
	}
	/* crouch
	float old_height = player->sprite.destination_rectangle.height;
	if (IsKeyDown(KEY_LEFT_CONTROL))
		player->sprite.destination_rectangle.height = PLAYER_HEIGHT / 2;
	else 
		player->sprite.destination_rectangle.height = PLAYER_HEIGHT;
	float height_diff = old_height - player->sprite.destination_rectangle.height;
	player->sprite.destination_rectangle.y += height_diff;
	*/
}

void ApplyGravity(Sprite* sprite, double delta_time)
{
	float max_gravity = 1000;
	float gravity = 3000;
	sprite->velocity.y += gravity * delta_time;
	if (sprite->velocity.y >= max_gravity)
	{
		sprite->velocity.y = max_gravity;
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
	player->collision.x = player->sprite.destination_rectangle.x + 18;
	player->collision.y = player->sprite.destination_rectangle.y + 10;
	player->collision.width = player->sprite.destination_rectangle.width - 36;
	player->collision.height = player->sprite.destination_rectangle.height - 14;
}

void UpdatePlatformCollision(Platform* platform)
{
	platform->collision.x = platform->sprite.destination_rectangle.x + 8;
	platform->collision.y = platform->sprite.destination_rectangle.y + 16;
	platform->collision.width = platform->sprite.destination_rectangle.width - 16;
	platform->collision.height = platform->sprite.destination_rectangle.height - 32;
}

void UpdateObstacleCollision(Obstacle* obstacle)
{
	if (obstacle->type == PLATFORM_LONG || obstacle->type == PLATFORM_SHORT)
	{
		obstacle->platform.collision.x = obstacle->platform.sprite.destination_rectangle.x + 8;
		obstacle->platform.collision.y = obstacle->platform.sprite.destination_rectangle.y + 16;
		obstacle->platform.collision.width = obstacle->platform.sprite.destination_rectangle.width - 16;
		obstacle->platform.collision.height = obstacle->platform.sprite.destination_rectangle.height - 32;
	}
	else if (obstacle->type == WALL)
	{
		obstacle->wall.platform.collision.x = obstacle->wall.platform.sprite.destination_rectangle.x + 8;
		obstacle->wall.platform.collision.y = obstacle->wall.platform.sprite.destination_rectangle.y + 16;
		obstacle->wall.platform.collision.width = obstacle->wall.platform.sprite.destination_rectangle.width - 16;
		obstacle->wall.platform.collision.height = obstacle->wall.platform.sprite.destination_rectangle.height - 32;
		obstacle->wall.collision.x = obstacle->wall.sprite.destination_rectangle.x + 8;
		obstacle->wall.collision.y = obstacle->wall.sprite.destination_rectangle.y + 4;
		obstacle->wall.collision.width = obstacle->wall.sprite.destination_rectangle.width - 16;
		obstacle->wall.collision.height = obstacle->wall.sprite.destination_rectangle.height - 8;

	}
	else if (obstacle->type == SPIKE)
	{
		obstacle->spike.platform.collision.x = obstacle->spike.platform.sprite.destination_rectangle.x + 8;
		obstacle->spike.platform.collision.y = obstacle->spike.platform.sprite.destination_rectangle.y + 16;
		obstacle->spike.platform.collision.width = obstacle->spike.platform.sprite.destination_rectangle.width - 16;
		obstacle->spike.platform.collision.height = obstacle->spike.platform.sprite.destination_rectangle.height - 32;
		if (obstacle->spike.single)
		{
			obstacle->spike.collision[0].center = (Vector2){ obstacle->spike.sprite[0].destination_rectangle.x + obstacle->spike.sprite[0].destination_rectangle.width / 2 - 1, obstacle->spike.sprite[0].destination_rectangle.y + obstacle->spike.sprite[0].destination_rectangle.width / 4 + 5 };
			obstacle->spike.collision[0].radius = obstacle->spike.sprite[0].destination_rectangle.width / 6;
		}
		else
		{
			obstacle->spike.collision[0].center = (Vector2){ obstacle->spike.sprite[0].destination_rectangle.x + obstacle->spike.sprite[0].destination_rectangle.width / 2 - 1, obstacle->spike.sprite[0].destination_rectangle.y + obstacle->spike.sprite[0].destination_rectangle.width / 4 + 5 };
			obstacle->spike.collision[0].radius = obstacle->spike.sprite[0].destination_rectangle.width / 6;
			obstacle->spike.collision[1].center = (Vector2){ obstacle->spike.sprite[1].destination_rectangle.x + obstacle->spike.sprite[1].destination_rectangle.width / 2 - 1, obstacle->spike.sprite[1].destination_rectangle.y + obstacle->spike.sprite[1].destination_rectangle.width / 4 + 5 };
			obstacle->spike.collision[1].radius = obstacle->spike.sprite[1].destination_rectangle.width / 6;
		}
	}
	else if (obstacle->type == BUTTON)
	{
		obstacle->button.collision.x = obstacle->button.sprite.destination_rectangle.x + 28;
		obstacle->button.collision.y = obstacle->button.sprite.destination_rectangle.y + 18;
		obstacle->button.collision.width = obstacle->button.sprite.destination_rectangle.width - 56;
		obstacle->button.collision.height = obstacle->button.sprite.destination_rectangle.height - 34;
	}
}

void UpdateCrystalCollision(Crystal* crystal)
{
	if (crystal->active)
	{
		crystal->collision.x = crystal->sprite.destination_rectangle.x + 24;
		crystal->collision.y = crystal->sprite.destination_rectangle.y + 16;
		crystal->collision.width = crystal->sprite.destination_rectangle.width - 48;
		crystal->collision.height = crystal->sprite.destination_rectangle.height - 32;
	}
}

void DeactivateCrystal(Crystal* crystal)
{
	crystal->collision.x = 0;
	crystal->collision.y = 0;
	crystal->collision.width = 0;
	crystal->collision.height = 0;
	crystal->active = false;
	crystal->sprite = (Sprite){ 0 };
}

void UpdateLaserCollision(Laser* laser)
{
	laser->collision.x = laser->sprite.destination_rectangle.x + 52;
	laser->collision.y = laser->sprite.destination_rectangle.y;
	laser->collision.width = laser->sprite.destination_rectangle.width - 104;
	laser->collision.height = laser->sprite.destination_rectangle.height;
}

void DeactivateLaser(Laser* laser)
{
	laser->active = false;
	laser->sprite.velocity.x = 0;
}

void ActivateLaser(Laser* laser)
{
	laser->active = true;
	laser->sprite.velocity.x = 200;
}

/*
void CheckPlayerCollisionX(Player* player, Platform* platform)
{
	UpdatePlayerCollision(player);
	UpdatePlatformCollision(platform);
	if (CheckCollisionRecs(player->collision, platform->collision))
	{
		if (player->sprite.velocity.x < 0) // od desno
			player->sprite.destination_rectangle.x = platform->collision.x + platform->collision.width - 18;
		else if (player->sprite.velocity.x > 0) // od levo
			player->sprite.destination_rectangle.x = platform->collision.x - player->collision.width - 18;
		player->sprite.velocity.x = 0;
	}
	UpdatePlayerCollision(player);
	UpdatePlatformCollision(platform);
}

void CheckPlayerCollisionY(Player* player, Platform* platform)
{
	UpdatePlayerCollision(player);
	UpdatePlatformCollision(platform);
	if (CheckCollisionRecs(player->collision, platform->collision))
	{
		if (player->sprite.velocity.y < 0) // od dole
			player->sprite.destination_rectangle.y = platform->collision.y + platform->collision.height + 14;
		else if (player->sprite.velocity.y > 0) // od gore
		{
			player->on_ground = true;
			player->sprite.destination_rectangle.y = platform->collision.y - player->collision.height - 10;
		}
		player->sprite.velocity.y = 0;
	}
	UpdatePlayerCollision(player);
	UpdatePlatformCollision(platform);
}
*/
void CheckPlayerCollisionX(Player* player, Obstacle* obstacle, Crystal* crystal, Laser* laser, GameState* game_state, Sound audio_dashcrystal, Sound audio_button, Sound audio_gameover_laser)
{
	UpdatePlayerCollision(player);
	UpdateObstacleCollision(obstacle);
	if (crystal->active)
		UpdateCrystalCollision(crystal);
	if (laser->active)
		UpdateLaserCollision(laser);
	if (obstacle->type == PLATFORM_LONG || obstacle->type == PLATFORM_SHORT)
	{
		if (CheckCollisionRecs(player->collision, obstacle->platform.collision))
		{
			if (player->sprite.velocity.x < 0) // od desno
				player->sprite.destination_rectangle.x = obstacle->platform.collision.x + obstacle->platform.collision.width - 18;
			else if (player->sprite.velocity.x > 0) // od levo
				player->sprite.destination_rectangle.x = obstacle->platform.collision.x - player->collision.width - 18;
			player->sprite.velocity.x = 0;
		}
	}
	else if (obstacle->type == WALL)
	{
		if (CheckCollisionRecs(player->collision, obstacle->wall.platform.collision))
		{
			if (player->sprite.velocity.x < 0) // od desno
				player->sprite.destination_rectangle.x = obstacle->wall.platform.collision.x + obstacle->wall.platform.collision.width - 18;
			else if (player->sprite.velocity.x > 0) // od levo
				player->sprite.destination_rectangle.x = obstacle->wall.platform.collision.x - player->collision.width - 18;
			player->sprite.velocity.x = 0;
		}
		if (CheckCollisionRecs(player->collision, obstacle->wall.collision))
		{
			if (player->sprite.velocity.x < 0) // od desno
				player->sprite.destination_rectangle.x = obstacle->wall.collision.x + obstacle->wall.collision.width - 18;
			else if (player->sprite.velocity.x > 0) // od levo
				player->sprite.destination_rectangle.x = obstacle->wall.collision.x - player->collision.width - 18;
			player->sprite.velocity.x = 0;
		}
	}
	else if (obstacle->type == SPIKE)
	{
		if (CheckCollisionRecs(player->collision, obstacle->spike.platform.collision))
		{
			if (player->sprite.velocity.x < 0) // od desno
				player->sprite.destination_rectangle.x = obstacle->spike.platform.collision.x + obstacle->spike.platform.collision.width - 18;
			else if (player->sprite.velocity.x > 0) // od levo
				player->sprite.destination_rectangle.x = obstacle->spike.platform.collision.x - player->collision.width - 18;
			player->sprite.velocity.x = 0;
		}
	}
	else if (obstacle->type == BUTTON)
	{
		if (CheckCollisionRecs(player->collision, obstacle->button.platform.collision))
		{
			if (player->sprite.velocity.x < 0) // od desno
				player->sprite.destination_rectangle.x = obstacle->button.platform.collision.x + obstacle->button.platform.collision.width - 18;
			else if (player->sprite.velocity.x > 0) // od levo
				player->sprite.destination_rectangle.x = obstacle->button.platform.collision.x - player->collision.width - 18;
			player->sprite.velocity.x = 0;
		}
		if (CheckCollisionRecs(player->collision, obstacle->button.collision))
		{
			if (IsKeyPressed(KEY_E))
			{
				*game_state = GAME_WAITING;
				if (!IsSoundPlaying(audio_button))
					PlaySound(audio_button);
				//printf("level_complete");
				if (laser->active)
					DeactivateLaser(laser);
			}
				
		}
	}
	if (CheckCollisionRecs(player->collision, crystal->collision) && crystal->active)
	{
		DeactivateCrystal(crystal);
		player->dashes += 5;
		if (!IsSoundPlaying(audio_dashcrystal))
			PlaySound(audio_dashcrystal);
	}
	if (CheckCollisionRecs(player->collision, laser->collision))
	{
		DeactivateLaser(laser);
		PlaySound(audio_gameover_laser);
		*game_state = GAMEOVER_MENU;
		player->alive = false;
		player->sprite.destination_rectangle.y += 12;
		return;
	}
	UpdatePlayerCollision(player);
	UpdateObstacleCollision(obstacle);
	if (crystal->active)
		UpdateCrystalCollision(crystal);
	if (laser->active)
		UpdateLaserCollision(laser);
}

void CheckPlayerCollisionY(Player* player, Obstacle* obstacle, Crystal* crystal, Laser* laser, GameState* game_state,Sound audio_dashcrystal, Sound audio_button, Sound audio_gameover_spike)
{
	UpdatePlayerCollision(player);
	UpdateObstacleCollision(obstacle);
	if (crystal->active)
		UpdateCrystalCollision(crystal);
	if (laser->active)
		UpdateLaserCollision(laser);
	if (obstacle->type == PLATFORM_LONG || obstacle->type == PLATFORM_SHORT)
	{
		if (CheckCollisionRecs(player->collision, obstacle->platform.collision))
		{
			if (player->sprite.velocity.y < 0) // od dole
				player->sprite.destination_rectangle.y = obstacle->platform.collision.y + obstacle->platform.collision.height + 14;
			else if (player->sprite.velocity.y > 0) // od gore
			{
				player->on_ground = true;
				player->sprite.destination_rectangle.y = obstacle->platform.collision.y - player->collision.height - 10;
			}
			player->sprite.velocity.y = 0;
		}
	}
	else if (obstacle->type == WALL)
	{
		if (CheckCollisionRecs(player->collision, obstacle->wall.platform.collision))
		{
			if (player->sprite.velocity.y < 0) // od dole
				player->sprite.destination_rectangle.y = obstacle->wall.platform.collision.y + obstacle->wall.platform.collision.height + 14;
			else if (player->sprite.velocity.y > 0) // od gore
			{
				player->on_ground = true;
				player->sprite.destination_rectangle.y = obstacle->wall.platform.collision.y - player->collision.height - 10;
			}
			player->sprite.velocity.y = 0;
		}
		if (CheckCollisionRecs(player->collision, obstacle->wall.collision))
		{
			if (player->sprite.velocity.y < 0) // od dole
				player->sprite.destination_rectangle.y = obstacle->wall.collision.y + obstacle->wall.collision.height + 14;
			else if (player->sprite.velocity.y > 0) // od gore
			{
				player->on_ground = true;
				player->sprite.destination_rectangle.y = obstacle->wall.collision.y - player->collision.height - 10;
			}
			player->sprite.velocity.y = 0;
		}
	}
	else if (obstacle->type == SPIKE)
	{
		if (CheckCollisionRecs(player->collision, obstacle->spike.platform.collision))
		{
			if (player->sprite.velocity.y < 0) // od dole
				player->sprite.destination_rectangle.y = obstacle->spike.platform.collision.y + obstacle->spike.platform.collision.height + 14;
			else if (player->sprite.velocity.y > 0) // od gore
			{
				player->on_ground = true;
				player->sprite.destination_rectangle.y = obstacle->spike.platform.collision.y - player->collision.height - 10;
			}
			player->sprite.velocity.y = 0;
		}
		if (obstacle->spike.single)
		{
			if (CheckCollisionCircleRec(obstacle->spike.collision[0].center, obstacle->spike.collision[0].radius, player->collision))
			{
				player->alive = false;
				player->sprite.destination_rectangle.y += 12;
				PlaySound(audio_gameover_spike);
				*game_state = GAMEOVER_MENU;
				return;
			}
		}
		else
		{
			if (CheckCollisionCircleRec(obstacle->spike.collision[0].center, obstacle->spike.collision[0].radius, player->collision))
			{
				player->alive = false;
				player->sprite.destination_rectangle.y += 12;
				PlaySound(audio_gameover_spike);
				*game_state = GAMEOVER_MENU;
				return;
			}
			if (CheckCollisionCircleRec(obstacle->spike.collision[1].center, obstacle->spike.collision[1].radius, player->collision))
			{
				player->alive = false;
				player->sprite.destination_rectangle.y += 12;
				PlaySound(audio_gameover_spike);
				*game_state = GAMEOVER_MENU;
				return;
			}
		}
	}
	else if (obstacle->type == BUTTON)
	{
		if (CheckCollisionRecs(player->collision, obstacle->button.platform.collision))
		{
			if (player->sprite.velocity.y < 0) // od dole
				player->sprite.destination_rectangle.y = obstacle->button.platform.collision.y + obstacle->button.platform.collision.height + 14;
			else if (player->sprite.velocity.y > 0) // od gore
			{
				player->on_ground = true;
				player->sprite.destination_rectangle.y = obstacle->button.platform.collision.y - player->collision.height - 10;
			}
			player->sprite.velocity.y = 0;
		}
		if (CheckCollisionRecs(player->collision, obstacle->button.collision))
		{
			if (IsKeyPressed(KEY_E))
			{
				*game_state = GAME_WAITING;
				if (!IsSoundPlaying(audio_button))
					PlaySound(audio_button);
				//printf("level_complete");
				if (laser->active)
					DeactivateLaser(laser);
			}
		}
	}
	if (CheckCollisionRecs(player->collision, crystal->collision) && crystal->active)
	{
		DeactivateCrystal(crystal);
		player->dashes += 5;
		if (!IsSoundPlaying(audio_dashcrystal))
			PlaySound(audio_dashcrystal);
	}
	/*
	if (CheckCollisionRecs(player->collision, laser->collision)) 
	{
		DeactivateLaser(laser);
		player->alive = false;
		player->sprite.destination_rectangle.y += 12;
		return;
	}
	*/
	UpdatePlayerCollision(player);
	UpdateObstacleCollision(obstacle);
	if (crystal->active)
		UpdateCrystalCollision(crystal);
	if (laser->active)
		UpdateLaserCollision(laser);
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

bool MenuButtonHovered(MenuButton button)
{
	if (CheckCollisionPointRec(GetMousePosition(), button.rec))
		return true;
	return false;
}

bool MenuButtonClicked(MenuButton button)
{
	if (MenuButtonHovered(button) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
		return true;
	return false;
}

Sprite InitSprite(SpriteType type, Texture2D texture, float x, float y)
{
	if (type == PLAYER)
	{
		return (Sprite)
		{
			PLAYER,
			texture,
			(Rectangle) { 0, 0, PLAYER_WIDTH, PLAYER_HEIGHT},
			(Rectangle) { x, y, PLAYER_WIDTH, PLAYER_HEIGHT},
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
			(Rectangle) { 0, 0, PLATFORM_LONG_WIDTH, PLATFORM_LONG_HEIGHT },
			(Rectangle) { x, y, PLATFORM_LONG_WIDTH * 2, PLATFORM_LONG_HEIGHT * 2 },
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
			(Rectangle) { 0, 0, PLATFORM_SHORT_WIDTH, PLATFORM_SHORT_HEIGHT },
			(Rectangle) { x, y, PLATFORM_SHORT_WIDTH * 2, PLATFORM_SHORT_HEIGHT * 2 },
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
			(Rectangle) { 0, 0, WALL_WIDTH, WALL_HEIGHT },
			(Rectangle) { x, y, WALL_WIDTH * 2, WALL_HEIGHT * 2 },
			(Vector2) { 0, 0 },
			0
		};
	}
	else if (type == SPIKE)
	{
		return (Sprite)
		{
			SPIKE,
			texture,
			(Rectangle) { 0, 0, SPIKE_WIDTH, SPIKE_HEIGHT },
			(Rectangle) { x, y, SPIKE_WIDTH * 1.5, SPIKE_HEIGHT * 1.5 },
			(Vector2) { 0, 0 },
			0
		};
	}
	else if (type == CRYSTAL)
	{
		return (Sprite)
		{
			CRYSTAL,
			texture,
			(Rectangle) { 0, 0, CRYSTAL_WIDTH, CRYSTAL_HEIGHT },
			(Rectangle) { x, y, CRYSTAL_WIDTH, CRYSTAL_HEIGHT },
			(Vector2) {	0, 0 },
			0
		};
	}
	else if (type == BUTTON)
	{
		return (Sprite)
		{
			BUTTON,
			texture,
			(Rectangle) { 0, 0, BUTTON_WIDTH, BUTTON_HEIGHT },
			(Rectangle) { x, y, BUTTON_WIDTH, BUTTON_HEIGHT },
			(Vector2) {	0, 0 },
			0
		};
	}
	else if (type == LASER)
	{
		return (Sprite)
		{
			LASER,
			texture,
			(Rectangle) { 0, 0, LASER_WIDTH, LASER_HEIGHT },
			(Rectangle) { x, y, LASER_WIDTH * 2, LASER_HEIGHT * 100 },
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
	platform.collision.y = platform.sprite.destination_rectangle.y + 16;
	platform.collision.width = platform.sprite.destination_rectangle.width - 16;
	platform.collision.height = platform.sprite.destination_rectangle.height - 32;
	return platform;
}

Wall InitWall(Texture2D texture, Texture2D texture_platform, float x, float y)
{
	Wall wall = (Wall)
	{
		InitPlatform1(PLATFORM_LONG, texture_platform, x, y),
		InitSprite(WALL, texture, x + 32, y - 94),
		(Rectangle) { 0, 0, 0, 0 }
	};
	wall.collision.x = wall.sprite.destination_rectangle.x + 8;
	wall.collision.y = wall.sprite.destination_rectangle.y + 4;
	wall.collision.width = wall.sprite.destination_rectangle.width - 16;
	wall.collision.height = wall.sprite.destination_rectangle.height - 8;
	return wall;
}

Spike InitSpike(bool type, Texture2D texture, Texture2D texture_platform, float x, float y)
{
	Spike spike;
	if (type)
	{
		spike = (Spike)
		{
			type,
			InitPlatform1(PLATFORM_SHORT, texture_platform, x, y),
			InitSprite(SPIKE, texture, x + 9, y - 18),
			InitSprite(SPIKE, texture, x + 9, y - 18),
			(Circle) { (Vector2) { 0, 0 }, 0 },
			(Circle) { (Vector2) { 0, 0 }, 0 }
		};
		spike.collision[0].center = (Vector2){ spike.sprite[0].destination_rectangle.x + spike.sprite[0].destination_rectangle.width / 2 - 1, spike.sprite[0].destination_rectangle.y + spike.sprite[0].destination_rectangle.width / 4 + 5};
		spike.collision[0].radius = spike.sprite[0].destination_rectangle.width / 6;
	}
	else
	{
		spike = (Spike)
		{
			type,
			InitPlatform1(PLATFORM_LONG, texture_platform, x, y),
			InitSprite(SPIKE, texture, x, y - 18),
			InitSprite(SPIKE, texture, x + 81, y - 18),
			(Circle) { (Vector2) { 0, 0 }, 0 },
			(Circle) { (Vector2) { 0, 0 }, 0 }
		};
		spike.collision[0].center = (Vector2){ spike.sprite[0].destination_rectangle.x + spike.sprite[0].destination_rectangle.width / 2 - 1, spike.sprite[0].destination_rectangle.y + spike.sprite[0].destination_rectangle.width / 4 + 5 };
		spike.collision[0].radius = spike.sprite[0].destination_rectangle.width / 6;
		spike.collision[1].center = (Vector2){ spike.sprite[1].destination_rectangle.x + spike.sprite[1].destination_rectangle.width / 2 - 1, spike.sprite[1].destination_rectangle.y + spike.sprite[1].destination_rectangle.width / 4 + 5 };
		spike.collision[1].radius = spike.sprite[1].destination_rectangle.width / 6;
	}
	return spike;
}

Crystal InitCrystal(Texture2D texture, float x, float y)
{
	Crystal crystal = (Crystal)
	{
		true,
		InitSprite(CRYSTAL, texture, x, y),
		(Rectangle) { 0, 0, 0, 0 },
	};
	crystal.collision.x = crystal.sprite.destination_rectangle.x + 24;
	crystal.collision.y = crystal.sprite.destination_rectangle.y + 16;
	crystal.collision.width = crystal.sprite.destination_rectangle.width - 48;
	crystal.collision.height = crystal.sprite.destination_rectangle.height - 32;
	return crystal;
}

Button InitButton(Texture2D texture, Texture2D texture_platform, float x, float y)
{
	Button button = (Button)
	{
		InitPlatform1(PLATFORM_LONG, texture_platform, x, y),
		InitSprite(BUTTON, texture, x + 31, y - 31),
		(Rectangle) { 0, 0, 0, 0 }
	};
	button.collision.x = button.sprite.destination_rectangle.x + 28;
	button.collision.y = button.sprite.destination_rectangle.y + 18;
	button.collision.width = button.sprite.destination_rectangle.width - 56;
	button.collision.height = button.sprite.destination_rectangle.height - 34;
	return button;
}

Laser InitLaser(Texture2D texture, float x, float y)
{
	Laser laser = (Laser)
	{
		false,
		InitSprite(LASER, texture, x, y),
		(Rectangle) { 0, 0, 0, 0 }
	};
	laser.collision.x = laser.sprite.destination_rectangle.x + 52;
	laser.collision.y = laser.sprite.destination_rectangle.y;
	laser.collision.width = laser.sprite.destination_rectangle.width - 104;
	laser.collision.height = laser.sprite.destination_rectangle.height;
	return laser;
}

MenuButton InitMenuButton(Rectangle rec, const char* text)
{
	MenuButton menu_button = (MenuButton)
	{
		rec,
		text
	};
	return menu_button;
}

void StopMusic(Music music1, Music music2, Music music3)
{
	if (IsMusicStreamPlaying(music1))
		StopMusicStream(music1);
	if (IsMusicStreamPlaying(music2))
		StopMusicStream(music2);
	if (IsMusicStreamPlaying(music3))
		StopMusicStream(music3);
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
	InitAudioDevice();
	SetExitKey(KEY_NULL);

	// Utility function from resource_dir.h to find the resources folder and set it as the current working directory so we can load from it
	SearchAndSetResourceDir("resources");

	// FPS proba
	int fps_target = 30;
	//SetTargetFPS(fps_target);

	// Load a texture from the resources directory
	Texture2D texture_background = LoadTexture("Background.png");
	Texture2D texture_player_idle = LoadTexture("Sima.png");
	Texture2D texture_player_run = LoadTexture("Sima-Run.png");
	Texture2D texture_player_dead = LoadTexture("Sima-Dead.png");
	Texture2D texture_platform_long = LoadTexture("Platform-Long.png");
	Texture2D texture_platform_short = LoadTexture("Platform-Short.png");
	Texture2D texture_wall = LoadTexture("Wall.png");
	Texture2D texture_spike = LoadTexture("Spike.png");
	Texture2D texture_crystal = LoadTexture("DashCrystal.png");
	Texture2D texture_button = LoadTexture("Button.png");
	Texture2D texture_laser = LoadTexture("Laser.png");

	// Audio
	Music audio_ingame_music = LoadMusicStream("ingame_music.wav");
	Music audio_mainmenu_music = LoadMusicStream("mainmenu_music.wav");
	Music audio_pausemenu_music = LoadMusicStream("pausemenu_music.wav");
	Music audio_gameover_music = LoadMusicStream("gameover_music.wav");
	Sound audio_jump = LoadSound("Jump.wav");
	Sound audio_dash = LoadSound("Dash.wav");
	Sound audio_run = LoadSound("Run.wav");
	Sound audio_dash_crystal = LoadSound("DashCrystal.wav");
	Sound audio_button = LoadSound("Button.wav");
	Sound audio_gameover_laser = LoadSound("GameOver_Time.wav");
	Sound audio_gameover_spike = LoadSound("GameOver_Environment.wav");
	Sound audio_gameover_fall = LoadSound("GameOver_Fall.wav");

	// Variables
	SetRandomSeed(time(NULL));
	double delta_time = GetFrameTime();
	//double player_animation_timer = GetTime();
	//double platform_animation_timer = GetTime();
	double time_elapsed = GetTime();
	int fps = GetFPS();
	char fps_text[10];
	char level_text[20];
	char platform_text[20];
	sprintf(fps_text, "%d", fps);
	int level = 20;
	int random_level = GetRandomValue(1, 5);
	int random_crystal = GetRandomValue(1, 10);
	double laser_timer = 10;
	//bool level_active = false;
	GameState game_state = MAIN_MENU;

	// Player variables
	int player_x = 400;
	int player_y = 200;
	float player_texture_count = 0;
	Player player = (Player)
	{
		InitSprite(PLAYER, texture_player_idle, player_x, player_y),
		(Rectangle) { player_x, player_y, PLAYER_WIDTH, PLAYER_HEIGHT },
		true,
		false,
		true,
		false,
		false,
		false,
		false,
		MAX_JUMPS,
		5
	};
	char dashes_left[10];
	char laser_time_left[32];

	// UI variables
	MenuButton main_start = InitMenuButton((Rectangle) { 600, 300, 400, 100 }, "START");
	MenuButton main_quit = InitMenuButton((Rectangle) { 600, 500, 400, 100 }, "QUIT");
	MenuButton pause_resume = InitMenuButton((Rectangle) { 600, 200, 400, 100 }, "RESUME");
	MenuButton pause_mainmenu = InitMenuButton((Rectangle) { 600, 400, 400, 100 }, "MAIN MENU");
	MenuButton pause_quit = InitMenuButton((Rectangle) { 600, 600, 400, 100 }, "QUIT");
	MenuButton gameover_retry = InitMenuButton((Rectangle) { 600, 300, 400, 100 }, "RETRY");
	MenuButton gameover_mainmenu = InitMenuButton((Rectangle) { 600, 450, 400, 100 }, "MAIN MENU");
	MenuButton gameover_quit = InitMenuButton((Rectangle) { 600, 600, 400, 100 }, "QUIT");
	

	// Platform/Level variables
	/*
	Platform platform1 = InitPlatform1(PLATFORM_LONG, texture_platform_long, 400, 300);
	Platform platform2 = InitPlatform1(PLATFORM_SHORT, texture_platform_short, 600, 300);
	//Platform platform3 = InitPlatform1(WALL, texture_wall, 332, 234);
	//Platform platform4 = InitPlatform1(WALL, texture_wall, 700, 234);
	//Platform platforms[] = {platform, platform2, platform3, platform4};
	Wall wall1 = InitWall(texture_wall, texture_platform_long, 700, 300);
	Spike spike1 = InitSpike(true, texture_spike, texture_platform_short, 150, 300);
	Spike spike2 = InitSpike(false, texture_spike, texture_platform_long, 230, 300);
	Crystal crystal1 = InitCrystal(texture_crystal, 500, 200);
	Button button1 = InitButton(texture_button, texture_platform_long, 900, 300);
	Obstacle obstacle1 = { .type = PLATFORM_LONG, .platform = platform1 };
	Obstacle obstacle2 = { .type = PLATFORM_SHORT, .platform = platform2 };
	Obstacle obstacle3 = { .type = WALL, .wall = wall1 };
	Obstacle obstacle4 = { .type = SPIKE, .spike = spike1 };
	Obstacle obstacle5 = { .type = SPIKE, .spike = spike2 };
	Obstacle obstacle6 = { .type = BUTTON, .button = button1 };
	*/
	Laser laser = InitLaser(texture_laser, 100, -200);
	//ActivateLaser(&laser);
	Obstacle obstacle = { 0 };
	Platform platform_long = { 0 };
	Platform platform_short = { 0 };
	Wall wall = { 0 };
	Spike spike = { 0 };
	Button button = { 0 };
	Crystal crystal = { 0 };
	Obstacle obstacles[MAX_LEVELS] = { 0 };
	Crystal crystals[MAX_LEVELS] = { 0 };
	/*
	// Level generation
	level_active = true;
	for (int i = 0; i < level; i++)
	{
		if (i == 0)
		{
			platform_long = InitPlatform1(PLATFORM_LONG, texture_platform_long, 400, 300);
			obstacle = (Obstacle){ .type = PLATFORM_LONG, .platform = platform_long };
			obstacles[i] = obstacle;
		}
		else if (i == level - 1)
		{
			if (obstacles[i - 1].type == PLATFORM_LONG)
				button = InitButton(texture_button, texture_platform_long, obstacles[i - 1].platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].platform.sprite.destination_rectangle.y);
			else if (obstacles[i - 1].type == PLATFORM_SHORT)
				button = InitButton(texture_button, texture_platform_long, obstacles[i - 1].platform.sprite.destination_rectangle.x + GAP_SMALL, obstacles[i - 1].platform.sprite.destination_rectangle.y);
			else if (obstacles[i - 1].type == WALL)
				button = InitButton(texture_button, texture_platform_long, obstacles[i - 1].wall.platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].wall.platform.sprite.destination_rectangle.y);
			else if (obstacles[i - 1].type == SPIKE)
			{
				if (obstacles[i - 1].spike.single)
					button = InitButton(texture_button, texture_platform_long, obstacles[i - 1].spike.platform.sprite.destination_rectangle.x + GAP_SMALL, obstacles[i - 1].spike.platform.sprite.destination_rectangle.y);
				else
					button = InitButton(texture_button, texture_platform_long, obstacles[i - 1].spike.platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].spike.platform.sprite.destination_rectangle.y);
			}
			obstacle = (Obstacle){ .type = BUTTON, .button = button };
			obstacles[i] = obstacle;
		}
		else
		{
			random_level = GetRandomValue(1, 5);
			random_crystal = GetRandomValue(1, 100);
			if (random_level == 1)
			{
				if (obstacles[i - 1].type == PLATFORM_LONG)
					platform_long = InitPlatform1(PLATFORM_LONG, texture_platform_long, obstacles[i - 1].platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].platform.sprite.destination_rectangle.y);
				else if (obstacles [i - 1].type == PLATFORM_SHORT)
					platform_long = InitPlatform1(PLATFORM_LONG, texture_platform_long, obstacles[i - 1].platform.sprite.destination_rectangle.x + GAP_SMALL, obstacles[i - 1].platform.sprite.destination_rectangle.y);
				else if (obstacles[i - 1].type == WALL)
					platform_long = InitPlatform1(PLATFORM_LONG, texture_platform_long, obstacles[i - 1].wall.platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].wall.platform.sprite.destination_rectangle.y);
				else if (obstacles[i - 1].type == SPIKE)
				{
					if (obstacles[i - 1].spike.single)
						platform_long = InitPlatform1(PLATFORM_LONG, texture_platform_long, obstacles[i - 1].spike.platform.sprite.destination_rectangle.x + GAP_SMALL, obstacles[i - 1].spike.platform.sprite.destination_rectangle.y);
					else
						platform_long = InitPlatform1(PLATFORM_LONG, texture_platform_long, obstacles[i - 1].spike.platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].spike.platform.sprite.destination_rectangle.y);
				}
				obstacle = (Obstacle){ .type = PLATFORM_LONG, .platform = platform_long };
				obstacles[i] = obstacle;
				if (random_crystal == 1)
				{
					crystal = InitCrystal(texture_crystal, obstacles[i].platform.sprite.destination_rectangle.x + 32, obstacles[i].platform.sprite.destination_rectangle.y - 32);
					crystals[i] = crystal;
				}
			}
			else if (random_level == 2)
			{
				if (obstacles[i - 1].type == PLATFORM_LONG)
					platform_short = InitPlatform1(PLATFORM_SHORT, texture_platform_short, obstacles[i - 1].platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].platform.sprite.destination_rectangle.y);
				else if (obstacles[i - 1].type == PLATFORM_SHORT)
					platform_short = InitPlatform1(PLATFORM_SHORT, texture_platform_short, obstacles[i - 1].platform.sprite.destination_rectangle.x + GAP_SMALL, obstacles[i - 1].platform.sprite.destination_rectangle.y);
				else if (obstacles[i - 1].type == WALL)
					platform_short = InitPlatform1(PLATFORM_SHORT, texture_platform_short, obstacles[i - 1].wall.platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].wall.platform.sprite.destination_rectangle.y);
				else if (obstacles[i - 1].type == SPIKE)
				{
					if (obstacles[i - 1].spike.single)
						platform_short = InitPlatform1(PLATFORM_SHORT, texture_platform_short, obstacles[i - 1].spike.platform.sprite.destination_rectangle.x + GAP_SMALL, obstacles[i - 1].spike.platform.sprite.destination_rectangle.y);
					else
						platform_short = InitPlatform1(PLATFORM_SHORT, texture_platform_short, obstacles[i - 1].spike.platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].spike.platform.sprite.destination_rectangle.y);
				}
				obstacle = (Obstacle){ .type = PLATFORM_SHORT, .platform = platform_short };
				obstacles[i] = obstacle;
				if (random_crystal == 1)
				{
					crystal = InitCrystal(texture_crystal, obstacles[i].platform.sprite.destination_rectangle.x, obstacles[i].platform.sprite.destination_rectangle.y - 32);
					crystals[i] = crystal;
				}
			}
			else if (random_level == 3)
			{
				if (obstacles[i - 1].type == PLATFORM_LONG)
					wall = InitWall(texture_wall, texture_platform_long, obstacles[i - 1].platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].platform.sprite.destination_rectangle.y);
				else if (obstacles[i - 1].type == PLATFORM_SHORT)
					wall = InitWall(texture_wall, texture_platform_long, obstacles[i - 1].platform.sprite.destination_rectangle.x + GAP_SMALL, obstacles[i - 1].platform.sprite.destination_rectangle.y);
				else if (obstacles[i - 1].type == WALL)
					wall = InitWall(texture_wall, texture_platform_long, obstacles[i - 1].wall.platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].wall.platform.sprite.destination_rectangle.y);
				else if (obstacles[i - 1].type == SPIKE)
				{
					if (obstacles[i - 1].spike.single)
						wall = InitWall(texture_wall, texture_platform_long, obstacles[i - 1].spike.platform.sprite.destination_rectangle.x + GAP_SMALL, obstacles[i - 1].spike.platform.sprite.destination_rectangle.y);
					else
						wall = InitWall(texture_wall, texture_platform_long, obstacles[i - 1].spike.platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].spike.platform.sprite.destination_rectangle.y);
				}
				obstacle = (Obstacle){ .type = WALL, .wall = wall };
				obstacles[i] = obstacle;
				if (random_crystal >= 1 && random_crystal <= 10)
				{
					crystal = InitCrystal(texture_crystal, obstacles[i].wall.sprite.destination_rectangle.x, obstacles[i].wall.sprite.destination_rectangle.y - 192);
					crystals[i] = crystal;
				}
			}
			else if (random_level == 4)
			{
				if (obstacles[i - 1].type == PLATFORM_LONG)
					spike = InitSpike(true, texture_spike, texture_platform_short, obstacles[i - 1].platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].platform.sprite.destination_rectangle.y);
				else if (obstacles[i - 1].type == PLATFORM_SHORT)
					spike = InitSpike(true, texture_spike, texture_platform_short, obstacles[i - 1].platform.sprite.destination_rectangle.x + GAP_SMALL, obstacles[i - 1].platform.sprite.destination_rectangle.y);
				else if (obstacles[i - 1].type == WALL)
					spike = InitSpike(true, texture_spike, texture_platform_short, obstacles[i - 1].wall.platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].wall.platform.sprite.destination_rectangle.y);
				else if (obstacles[i - 1].type == SPIKE)
				{
					if (obstacles[i - 1].spike.single)
						spike = InitSpike(true, texture_spike, texture_platform_short, obstacles[i - 1].spike.platform.sprite.destination_rectangle.x + GAP_SMALL, obstacles[i - 1].spike.platform.sprite.destination_rectangle.y);
					else
						spike = InitSpike(true, texture_spike, texture_platform_short, obstacles[i - 1].spike.platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].spike.platform.sprite.destination_rectangle.y);
				}
				obstacle = (Obstacle){ .type = SPIKE, .spike = spike };
				obstacles[i] = obstacle;
				if (random_crystal >= 1 && random_crystal <= 10)
				{
					crystal = InitCrystal(texture_crystal, obstacles[i].spike.platform.sprite.destination_rectangle.x, obstacles[i].spike.platform.sprite.destination_rectangle.y - 64);
					crystals[i] = crystal;
				}
			}
			else if (random_level == 5)
			{
				if (obstacles[i - 1].type == PLATFORM_LONG)
					spike = InitSpike(false, texture_spike, texture_platform_long, obstacles[i - 1].platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].platform.sprite.destination_rectangle.y);
				else if (obstacles[i - 1].type == PLATFORM_SHORT)
					spike = InitSpike(false, texture_spike, texture_platform_long, obstacles[i - 1].platform.sprite.destination_rectangle.x + GAP_SMALL, obstacles[i - 1].platform.sprite.destination_rectangle.y);
				else if (obstacles[i - 1].type == WALL)
					spike = InitSpike(false, texture_spike, texture_platform_long, obstacles[i - 1].wall.platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].wall.platform.sprite.destination_rectangle.y);
				else if (obstacles[i - 1].type == SPIKE)
				{
					if (obstacles[i - 1].spike.single)
						spike = InitSpike(false, texture_spike, texture_platform_long, obstacles[i - 1].spike.platform.sprite.destination_rectangle.x + GAP_SMALL, obstacles[i - 1].spike.platform.sprite.destination_rectangle.y);
					else
						spike = InitSpike(false, texture_spike, texture_platform_long, obstacles[i - 1].spike.platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].spike.platform.sprite.destination_rectangle.y);
				}
				obstacle = (Obstacle){ .type = SPIKE, .spike = spike };
				obstacles[i] = obstacle;
				if (random_crystal >= 1 && random_crystal <= 10)
				{
					crystal = InitCrystal(texture_crystal, obstacles[i].spike.platform.sprite.destination_rectangle.x + 32, obstacles[i].spike.platform.sprite.destination_rectangle.y - 32);
					crystals[i] = crystal;
				}
			}
		}
	}
	*/


	// Camera variables
	Camera2D camera = { 0 };
	camera.target = (Vector2) { player_x + PLAYER_WIDTH / 2, player_y + PLAYER_HEIGHT / 2 };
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
		if (delta_time > MAX_DELTA_TIME)
			delta_time = MAX_DELTA_TIME;

		// Audio
		UpdateMusicStream(audio_ingame_music);
		UpdateMusicStream(audio_mainmenu_music);
		UpdateMusicStream(audio_pausemenu_music);
		UpdateMusicStream(audio_gameover_music);


		// Level behaviour
		sprintf(level_text, "LEVEL:%d", (level - 20) / 10);
		sprintf(platform_text, "PLATFORMS:%d", level - 10);
		if (game_state == GAME_ACTIVE)
		{
			if (!IsMusicStreamPlaying(audio_ingame_music))
				PlayMusicStream(audio_ingame_music);
			StopMusic(audio_mainmenu_music, audio_pausemenu_music, audio_gameover_music);
			if (laser.active)
				ApplyVelocityX(&laser.sprite, delta_time);
			if (time_elapsed > laser_timer && !laser.active)
				ActivateLaser(&laser);
			else
				sprintf(laser_time_left, "LASER IN:%.1f", laser_timer - time_elapsed);
			if (IsKeyPressed(KEY_ESCAPE))
			{
				game_state = PAUSE_MENU;
				laser_timer = laser_timer - time_elapsed;
			}
			// Player movement
			if (player.alive)
			{
				sprintf(dashes_left, "DASHES:%d", player.dashes);
				PlayerMovement(&player, delta_time, audio_jump, audio_dash, audio_run);
				if (!player.dashing)
					ApplyGravity(&player.sprite, delta_time);
				ApplyVelocityX(&player.sprite, delta_time);
				for (int i = 0; i < level && player.alive; i++)
					CheckPlayerCollisionX(&player, &obstacles[i], &crystals[i], &laser, &game_state, audio_dash_crystal, audio_button, audio_gameover_laser);
				ApplyVelocityY(&player.sprite, delta_time);
				for (int i = 0; i < level && player.alive; i++)
					CheckPlayerCollisionY(&player, &obstacles[i], &crystals[i], &laser, &game_state, audio_dash_crystal, audio_button, audio_gameover_spike);
				if (player.collision.y > obstacles[0].platform.collision.y + 200)
				{
					player.alive = false;
					PlaySound(audio_gameover_fall);
					game_state = GAMEOVER_MENU;
				}
			}
			/*
			else
			{
				game_state = false;
			}
			*/
		}
		else
		{
			// Laser
			DeactivateLaser(&laser);
			// Main Menu
			if (game_state == GAME_WAITING)
			{
				// Level generation
				game_state = GAME_ACTIVE;
				laser_timer = time_elapsed + 10;
				laser.sprite.destination_rectangle.x = player.sprite.destination_rectangle.x - 300;
				laser.sprite.destination_rectangle.y = player.sprite.destination_rectangle.y - 400;
				for (int i = 0; i < level; i++)
				{
					if (i == 0)
					{
						platform_long = InitPlatform1(PLATFORM_LONG, texture_platform_long, player.sprite.destination_rectangle.x, player.sprite.destination_rectangle.y + 100);
						obstacle = (Obstacle){ .type = PLATFORM_LONG, .platform = platform_long };
						obstacles[i] = obstacle;
					}
					else if (i == level - 1)
					{
						if (obstacles[i - 1].type == PLATFORM_LONG)
							button = InitButton(texture_button, texture_platform_long, obstacles[i - 1].platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].platform.sprite.destination_rectangle.y);
						else if (obstacles[i - 1].type == PLATFORM_SHORT)
							button = InitButton(texture_button, texture_platform_long, obstacles[i - 1].platform.sprite.destination_rectangle.x + GAP_SMALL, obstacles[i - 1].platform.sprite.destination_rectangle.y);
						else if (obstacles[i - 1].type == WALL)
							button = InitButton(texture_button, texture_platform_long, obstacles[i - 1].wall.platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].wall.platform.sprite.destination_rectangle.y);
						else if (obstacles[i - 1].type == SPIKE)
						{
							if (obstacles[i - 1].spike.single)
								button = InitButton(texture_button, texture_platform_long, obstacles[i - 1].spike.platform.sprite.destination_rectangle.x + GAP_SMALL, obstacles[i - 1].spike.platform.sprite.destination_rectangle.y);
							else
								button = InitButton(texture_button, texture_platform_long, obstacles[i - 1].spike.platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].spike.platform.sprite.destination_rectangle.y);
						}
						obstacle = (Obstacle){ .type = BUTTON, .button = button };
						obstacles[i] = obstacle;
					}
					else
					{
						random_level = GetRandomValue(1, 5);
						random_crystal = GetRandomValue(1, 100);
						if (random_level == 1)
						{
							if (obstacles[i - 1].type == PLATFORM_LONG)
								platform_long = InitPlatform1(PLATFORM_LONG, texture_platform_long, obstacles[i - 1].platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].platform.sprite.destination_rectangle.y);
							else if (obstacles[i - 1].type == PLATFORM_SHORT)
								platform_long = InitPlatform1(PLATFORM_LONG, texture_platform_long, obstacles[i - 1].platform.sprite.destination_rectangle.x + GAP_SMALL, obstacles[i - 1].platform.sprite.destination_rectangle.y);
							else if (obstacles[i - 1].type == WALL)
								platform_long = InitPlatform1(PLATFORM_LONG, texture_platform_long, obstacles[i - 1].wall.platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].wall.platform.sprite.destination_rectangle.y);
							else if (obstacles[i - 1].type == SPIKE)
							{
								if (obstacles[i - 1].spike.single)
									platform_long = InitPlatform1(PLATFORM_LONG, texture_platform_long, obstacles[i - 1].spike.platform.sprite.destination_rectangle.x + GAP_SMALL, obstacles[i - 1].spike.platform.sprite.destination_rectangle.y);
								else
									platform_long = InitPlatform1(PLATFORM_LONG, texture_platform_long, obstacles[i - 1].spike.platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].spike.platform.sprite.destination_rectangle.y);
							}
							obstacle = (Obstacle){ .type = PLATFORM_LONG, .platform = platform_long };
							obstacles[i] = obstacle;
							if (random_crystal == 1)
							{
								crystal = InitCrystal(texture_crystal, obstacles[i].platform.sprite.destination_rectangle.x + 32, obstacles[i].platform.sprite.destination_rectangle.y - 32);
								crystals[i] = crystal;
							}
						}
						else if (random_level == 2)
						{
							if (obstacles[i - 1].type == PLATFORM_LONG)
								platform_short = InitPlatform1(PLATFORM_SHORT, texture_platform_short, obstacles[i - 1].platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].platform.sprite.destination_rectangle.y);
							else if (obstacles[i - 1].type == PLATFORM_SHORT)
								platform_short = InitPlatform1(PLATFORM_SHORT, texture_platform_short, obstacles[i - 1].platform.sprite.destination_rectangle.x + GAP_SMALL, obstacles[i - 1].platform.sprite.destination_rectangle.y);
							else if (obstacles[i - 1].type == WALL)
								platform_short = InitPlatform1(PLATFORM_SHORT, texture_platform_short, obstacles[i - 1].wall.platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].wall.platform.sprite.destination_rectangle.y);
							else if (obstacles[i - 1].type == SPIKE)
							{
								if (obstacles[i - 1].spike.single)
									platform_short = InitPlatform1(PLATFORM_SHORT, texture_platform_short, obstacles[i - 1].spike.platform.sprite.destination_rectangle.x + GAP_SMALL, obstacles[i - 1].spike.platform.sprite.destination_rectangle.y);
								else
									platform_short = InitPlatform1(PLATFORM_SHORT, texture_platform_short, obstacles[i - 1].spike.platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].spike.platform.sprite.destination_rectangle.y);
							}
							obstacle = (Obstacle){ .type = PLATFORM_SHORT, .platform = platform_short };
							obstacles[i] = obstacle;
							if (random_crystal == 1)
							{
								crystal = InitCrystal(texture_crystal, obstacles[i].platform.sprite.destination_rectangle.x, obstacles[i].platform.sprite.destination_rectangle.y - 32);
								crystals[i] = crystal;
							}
						}
						else if (random_level == 3)
						{
							if (obstacles[i - 1].type == PLATFORM_LONG)
								wall = InitWall(texture_wall, texture_platform_long, obstacles[i - 1].platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].platform.sprite.destination_rectangle.y);
							else if (obstacles[i - 1].type == PLATFORM_SHORT)
								wall = InitWall(texture_wall, texture_platform_long, obstacles[i - 1].platform.sprite.destination_rectangle.x + GAP_SMALL, obstacles[i - 1].platform.sprite.destination_rectangle.y);
							else if (obstacles[i - 1].type == WALL)
								wall = InitWall(texture_wall, texture_platform_long, obstacles[i - 1].wall.platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].wall.platform.sprite.destination_rectangle.y);
							else if (obstacles[i - 1].type == SPIKE)
							{
								if (obstacles[i - 1].spike.single)
									wall = InitWall(texture_wall, texture_platform_long, obstacles[i - 1].spike.platform.sprite.destination_rectangle.x + GAP_SMALL, obstacles[i - 1].spike.platform.sprite.destination_rectangle.y);
								else
									wall = InitWall(texture_wall, texture_platform_long, obstacles[i - 1].spike.platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].spike.platform.sprite.destination_rectangle.y);
							}
							obstacle = (Obstacle){ .type = WALL, .wall = wall };
							obstacles[i] = obstacle;
							if (random_crystal >= 1 && random_crystal <= 10)
							{
								crystal = InitCrystal(texture_crystal, obstacles[i].wall.sprite.destination_rectangle.x, obstacles[i].wall.sprite.destination_rectangle.y - 192);
								crystals[i] = crystal;
							}
						}
						else if (random_level == 4)
						{
							if (obstacles[i - 1].type == PLATFORM_LONG)
								spike = InitSpike(true, texture_spike, texture_platform_short, obstacles[i - 1].platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].platform.sprite.destination_rectangle.y);
							else if (obstacles[i - 1].type == PLATFORM_SHORT)
								spike = InitSpike(true, texture_spike, texture_platform_short, obstacles[i - 1].platform.sprite.destination_rectangle.x + GAP_SMALL, obstacles[i - 1].platform.sprite.destination_rectangle.y);
							else if (obstacles[i - 1].type == WALL)
								spike = InitSpike(true, texture_spike, texture_platform_short, obstacles[i - 1].wall.platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].wall.platform.sprite.destination_rectangle.y);
							else if (obstacles[i - 1].type == SPIKE)
							{
								if (obstacles[i - 1].spike.single)
									spike = InitSpike(true, texture_spike, texture_platform_short, obstacles[i - 1].spike.platform.sprite.destination_rectangle.x + GAP_SMALL, obstacles[i - 1].spike.platform.sprite.destination_rectangle.y);
								else
									spike = InitSpike(true, texture_spike, texture_platform_short, obstacles[i - 1].spike.platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].spike.platform.sprite.destination_rectangle.y);
							}
							obstacle = (Obstacle){ .type = SPIKE, .spike = spike };
							obstacles[i] = obstacle;
							if (random_crystal >= 1 && random_crystal <= 10)
							{
								crystal = InitCrystal(texture_crystal, obstacles[i].spike.platform.sprite.destination_rectangle.x, obstacles[i].spike.platform.sprite.destination_rectangle.y - 64);
								crystals[i] = crystal;
							}
						}
						else if (random_level == 5)
						{
							if (obstacles[i - 1].type == PLATFORM_LONG)
								spike = InitSpike(false, texture_spike, texture_platform_long, obstacles[i - 1].platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].platform.sprite.destination_rectangle.y);
							else if (obstacles[i - 1].type == PLATFORM_SHORT)
								spike = InitSpike(false, texture_spike, texture_platform_long, obstacles[i - 1].platform.sprite.destination_rectangle.x + GAP_SMALL, obstacles[i - 1].platform.sprite.destination_rectangle.y);
							else if (obstacles[i - 1].type == WALL)
								spike = InitSpike(false, texture_spike, texture_platform_long, obstacles[i - 1].wall.platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].wall.platform.sprite.destination_rectangle.y);
							else if (obstacles[i - 1].type == SPIKE)
							{
								if (obstacles[i - 1].spike.single)
									spike = InitSpike(false, texture_spike, texture_platform_long, obstacles[i - 1].spike.platform.sprite.destination_rectangle.x + GAP_SMALL, obstacles[i - 1].spike.platform.sprite.destination_rectangle.y);
								else
									spike = InitSpike(false, texture_spike, texture_platform_long, obstacles[i - 1].spike.platform.sprite.destination_rectangle.x + GAP_BIG, obstacles[i - 1].spike.platform.sprite.destination_rectangle.y);
							}
							obstacle = (Obstacle){ .type = SPIKE, .spike = spike };
							obstacles[i] = obstacle;
							if (random_crystal >= 1 && random_crystal <= 10)
							{
								crystal = InitCrystal(texture_crystal, obstacles[i].spike.platform.sprite.destination_rectangle.x + 32, obstacles[i].spike.platform.sprite.destination_rectangle.y - 32);
								crystals[i] = crystal;
							}
						}
					}
				}
				level += 10;
				
			}
			else 
			{
				if (game_state == MAIN_MENU)
				{
					if (!IsMusicStreamPlaying(audio_mainmenu_music))
						PlayMusicStream(audio_mainmenu_music);
					StopMusic(audio_ingame_music, audio_pausemenu_music, audio_gameover_music);
					if (MenuButtonClicked(main_start))
						game_state = GAME_WAITING;
					if (MenuButtonClicked(main_quit))
						CloseWindow();
					level = 20;
				}
				else if (game_state == PAUSE_MENU)
				{
					if (!IsMusicStreamPlaying(audio_pausemenu_music))
						PlayMusicStream(audio_pausemenu_music);
					StopMusic(audio_mainmenu_music, audio_ingame_music, audio_gameover_music);
					/*
					if (IsKeyPressed(KEY_ESCAPE))
					{
						game_state = GAME_ACTIVE;
						laser_timer = laser_timer + time_elapsed;
					}
					*/
					sprintf(laser_time_left, "LASER IN:%.1f", laser_timer);
					if (laser_timer < 0)
						laser_time_left[0] = '\0';
					if (MenuButtonClicked(pause_resume))
					{
						game_state = GAME_ACTIVE;
						laser_timer = laser_timer + time_elapsed;
					}
					if (MenuButtonClicked(pause_mainmenu))
						game_state = MAIN_MENU;
					if (MenuButtonClicked(pause_quit))
						CloseWindow();

				}
				else if (game_state == GAMEOVER_MENU)
				{
					if (!IsMusicStreamPlaying(audio_gameover_music))
						PlayMusicStream(audio_gameover_music);
					StopMusic(audio_mainmenu_music, audio_pausemenu_music, audio_ingame_music);
					laser_time_left[0] = '\0';
					if (MenuButtonClicked(gameover_retry))
					{
						game_state = GAME_ACTIVE;
						laser_timer = time_elapsed + 10;
						player.alive = true;
						player.sprite.destination_rectangle.x = obstacles[0].platform.collision.x;
						player.sprite.destination_rectangle.y = obstacles[0].platform.collision.y - 200;
						laser.sprite.destination_rectangle.x = player.sprite.destination_rectangle.x - 300;
						laser.sprite.destination_rectangle.y = player.sprite.destination_rectangle.y - 400;
					}
					if (MenuButtonClicked(gameover_mainmenu))
					{
						game_state = MAIN_MENU;
						player.alive = true;
					}	
					if (MenuButtonClicked(gameover_quit))
						CloseWindow();
				}
			}
		}

		//CheckPlayerCollisionX(&player, (Rectangle) { 300, 300, 640, 32 });	//PROBA
		//CheckPlayerCollisionX(&player, (Rectangle) { 268, 236, 32, 64 });	//PROBA
		//CheckPlayerCollisionX(&player, (Rectangle) { 940, 236, 32, 64 });	//PROBA
		//CheckPlayerCollisionY(&player, (Rectangle) { 300, 300, 640, 32 });	//PROBA
		//CheckPlayerCollisionY(&player, (Rectangle) { 268, 236, 32, 64 });	//PROBA
		//CheckPlayerCollisionY(&player, (Rectangle) { 940, 236, 32, 64 });	//PROBA
		//printf("%s", player.on_ground? "on ground" : "");

		// player animations (Idle/Run/Dead)
		if (!player.alive)
		{
			player.sprite.texture = texture_player_dead;
		}
		else if (player.moving)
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
			player.sprite.source_rectangle = (Rectangle){ player.sprite.texture_count, 0, PLAYER_WIDTH, PLAYER_HEIGHT };
		else
			player.sprite.source_rectangle = (Rectangle){ player.sprite.texture_count, 0, -PLAYER_WIDTH, PLAYER_HEIGHT };


		// platform animations
		for (int i = 0; i < level; i++)
		{
			if (obstacles[i].type == PLATFORM_LONG || obstacles[i].type == PLATFORM_SHORT)
			{
				Animation(&obstacles[i].platform.sprite, 3, 1.5, delta_time);
				obstacles[i].platform.sprite.source_rectangle = (Rectangle){ obstacles[i].platform.sprite.texture_count, 0, obstacles[i].platform.sprite.source_rectangle.width, obstacles[i].platform.sprite.source_rectangle.height };
			}
			else if (obstacles[i].type == WALL)
			{
				Animation(&obstacles[i].wall.platform.sprite, 3, 1.5, delta_time);
				obstacles[i].wall.platform.sprite.source_rectangle = (Rectangle){ obstacles[i].wall.platform.sprite.texture_count, 0, obstacles[i].wall.platform.sprite.source_rectangle.width, obstacles[i].wall.platform.sprite.source_rectangle.height };
				Animation(&obstacles[i].wall.sprite, 3, 1.5, delta_time);
				obstacles[i].wall.sprite.source_rectangle = (Rectangle){ obstacles[i].wall.sprite.texture_count, 0, obstacles[i].wall.sprite.source_rectangle.width, obstacles[i].wall.sprite.source_rectangle.height };
			}
			else if (obstacles[i].type == SPIKE)
			{
				Animation(&obstacles[i].spike.platform.sprite, 3, 1.5, delta_time);
				obstacles[i].spike.platform.sprite.source_rectangle = (Rectangle){ obstacles[i].spike.platform.sprite.texture_count, 0, obstacles[i].spike.platform.sprite.source_rectangle.width, obstacles[i].spike.platform.sprite.source_rectangle.height };
				if (obstacles[i].spike.single)
				{
					Animation(&obstacles[i].spike.sprite[0], 12, 6, delta_time);
					obstacles[i].spike.sprite[0].source_rectangle = (Rectangle){obstacles[i].spike.sprite[0].texture_count, 0, obstacles[i].spike.sprite[0].source_rectangle.width, obstacles[i].spike.sprite[0].source_rectangle.height};
				}
				else
				{
					Animation(&obstacles[i].spike.sprite[0], 12, 6, delta_time);
					obstacles[i].spike.sprite[0].source_rectangle = (Rectangle){ obstacles[i].spike.sprite[0].texture_count, 0, obstacles[i].spike.sprite[0].source_rectangle.width, obstacles[i].spike.sprite[0].source_rectangle.height };
					Animation(&obstacles[i].spike.sprite[1], 12, 6, delta_time);
					obstacles[i].spike.sprite[1].source_rectangle = (Rectangle){ obstacles[i].spike.sprite[1].texture_count, 0, obstacles[i].spike.sprite[1].source_rectangle.width, obstacles[i].spike.sprite[1].source_rectangle.height };
				}
			}
			else if (obstacles[i].type == BUTTON)
			{
				Animation(&obstacles[i].button.platform.sprite, 3, 1.5, delta_time);
				obstacles[i].button.platform.sprite.source_rectangle = (Rectangle){ obstacles[i].button.platform.sprite.texture_count, 0, obstacles[i].button.platform.sprite.source_rectangle.width, obstacles[i].button.platform.sprite.source_rectangle.height };
			}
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
		for (int i = 0; i < level; i++)
		{
			if (obstacles[i].type == PLATFORM_LONG || obstacles[i].type == PLATFORM_SHORT)
				DrawTexturePro(obstacles[i].platform.sprite.texture, obstacles[i].platform.sprite.source_rectangle, obstacles[i].platform.sprite.destination_rectangle, (Vector2) { 0, 0 }, 0, WHITE);
			else if (obstacles[i].type == WALL)
			{
				DrawTexturePro(obstacles[i].wall.platform.sprite.texture, obstacles[i].wall.platform.sprite.source_rectangle, obstacles[i].wall.platform.sprite.destination_rectangle, (Vector2) { 0, 0 }, 0, WHITE);
				DrawTexturePro(obstacles[i].wall.sprite.texture, obstacles[i].wall.sprite.source_rectangle, obstacles[i].wall.sprite.destination_rectangle, (Vector2) { 0, 0 }, 0, WHITE);
			}
			else if (obstacles[i].type == SPIKE)
			{
				DrawTexturePro(obstacles[i].spike.platform.sprite.texture, obstacles[i].spike.platform.sprite.source_rectangle, obstacles[i].spike.platform.sprite.destination_rectangle, (Vector2) { 0, 0 }, 0, WHITE);
				if (obstacles[i].spike.single)
				{
					DrawTexturePro(obstacles[i].spike.sprite[0].texture, obstacles[i].spike.sprite[0].source_rectangle, obstacles[i].spike.sprite[0].destination_rectangle, (Vector2) { 0, 0 }, 0, WHITE);
				}
				else
				{
					DrawTexturePro(obstacles[i].spike.sprite[0].texture, obstacles[i].spike.sprite[0].source_rectangle, obstacles[i].spike.sprite[0].destination_rectangle, (Vector2) { 0, 0 }, 0, WHITE);
					DrawTexturePro(obstacles[i].spike.sprite[1].texture, obstacles[i].spike.sprite[1].source_rectangle, obstacles[i].spike.sprite[1].destination_rectangle, (Vector2) { 0, 0 }, 0, WHITE);
				}
			}
			else if (obstacles[i].type == BUTTON)
			{
				DrawTexturePro(obstacles[i].button.platform.sprite.texture, obstacles[i].button.platform.sprite.source_rectangle, obstacles[i].button.platform.sprite.destination_rectangle, (Vector2) { 0, 0 }, 0, WHITE);
				DrawTexturePro(obstacles[i].button.sprite.texture, obstacles[i].button.sprite.source_rectangle, obstacles[i].button.sprite.destination_rectangle, (Vector2) { 0, 0 }, 0, WHITE);
			}
			//DrawTexturePro(platforms[i].sprite.texture, platforms[i].sprite.source_rectangle, platforms[i].sprite.destination_rectangle, (Vector2) { 0, 0 }, 0, WHITE);
			//DrawRectangleRec(platforms[i].collision, RED);
		}
		for (int i = 0; i < level; i++)
		{
			if (crystals[i].active)
				DrawTexturePro(crystals[i].sprite.texture, crystals[i].sprite.source_rectangle, crystals[i].sprite.destination_rectangle, (Vector2) { 0, 0 }, 0, WHITE);
		}
		DrawTexturePro(laser.sprite.texture, laser.sprite.source_rectangle, laser.sprite.destination_rectangle, (Vector2) { 0, 0 }, 0, WHITE);
		// draw player
		DrawTexturePro(player.sprite.texture, player.sprite.source_rectangle, player.sprite.destination_rectangle, (Vector2) { 0, 0 }, 0, WHITE); // (texture, source(koji deo pnga da draw), destination(gde da ga draw u igri), origin(gde je tacka oko koje se rotira(relativno na gde se on nalazi), rotacija, boja(WHITE-default(ne menja nista)))


		// proba asseta
		//DrawTexturePro(wall1.platform.sprite.texture, wall1.platform.sprite.source_rectangle, wall1.platform.sprite.destination_rectangle, (Vector2) { 0, 0 }, 0, WHITE);
		//DrawTexturePro(wall1.sprite.texture, wall1.sprite.source_rectangle, wall1.sprite.destination_rectangle, (Vector2) { 0, 0 }, 0, WHITE);
		//DrawTexturePro(spike1.platform.sprite.texture, spike1.platform.sprite.source_rectangle, spike1.platform.sprite.destination_rectangle, (Vector2) { 0, 0 }, 0, WHITE);
		//DrawTexturePro(spike1.sprite[0].texture, spike1.sprite[0].source_rectangle, spike1.sprite[0].destination_rectangle, (Vector2) { 0, 0 }, 0, WHITE);
		//DrawTexturePro(spike2.platform.sprite.texture, spike2.platform.sprite.source_rectangle, spike2.platform.sprite.destination_rectangle, (Vector2) { 0, 0 }, 0, WHITE);
		//DrawTexturePro(spike2.sprite[0].texture, spike2.sprite[0].source_rectangle, spike2.sprite[0].destination_rectangle, (Vector2) { 0, 0 }, 0, WHITE);
		//DrawTexturePro(spike2.sprite[1].texture, spike2.sprite[1].source_rectangle, spike2.sprite[1].destination_rectangle, (Vector2) { 0, 0 }, 0, WHITE);
		//DrawTexturePro(crystal.sprite.texture, crystal.sprite.source_rectangle, crystal.sprite.destination_rectangle, (Vector2) { 0, 0 }, 0, WHITE);


		//DrawRectangleRec(wall1.platform.collision, RED);
		//DrawRectangleRec(wall1.collision, RED);
		//DrawRectangleRec(spike1.platform.collision, RED);
		//DrawCircleV( spike1.collision[0].center, spike1.collision[0].radius , RED);
		//DrawRectangleRec(spike2.platform.collision, RED);
		//DrawCircleV( spike2.collision[0].center, spike2.collision[0].radius, RED);
		//DrawCircleV( spike2.collision[1].center, spike2.collision[1].radius, RED);
		//DrawRectangleRec(crystal.collision, RED);
		//DrawRectangleRec(player.collision, BLUE);
		//DrawRectangleRec(button.platform.collision, RED);
		//DrawRectangleRec(button.collision, GREEN);
		//DrawRectangleRec(laser.collision, RED);

		EndMode2D();

		// UI
		DrawText(fps_text, 5, 0, 50, RED); // fps
		if (laser.active)
		{
			DrawText("LASER ACTIVE", 800 - MeasureText("LASER ACTIVE", 50) / 2, 0, 50, RED);
		}
		else
		{
			DrawText(laser_time_left, 800 - MeasureText(laser_time_left, 50) / 2, 0, 50, YELLOW);
		}
		if (player.dashes > 0)
		{
			DrawText(dashes_left, 1595 - MeasureText(dashes_left, 50), 0, 50, YELLOW);
		}
		else
			DrawText(dashes_left, 1595 - MeasureText(dashes_left, 50), 0, 50, RED);
		DrawText(level_text, 5, 850, 50, YELLOW);
		DrawText(platform_text, 1595 - MeasureText(platform_text, 50), 850, 50, YELLOW);
		
		// Main Menu
		if (game_state == MAIN_MENU)
		{
			DrawRectangle(0, 0, 1600, 900, DARKGRAY);
			DrawRectangleRounded(main_start.rec, 0.5, 1, BLACK);
			DrawText(main_start.text, main_start.rec.x + (main_start.rec.width - MeasureText(main_start.text, 50)) / 2, main_start.rec.y + (main_start.rec.height - 50) / 2, 50, YELLOW);
			DrawRectangleRounded(main_quit.rec, 0.5, 1, BLACK);
			DrawText(main_quit.text, main_quit.rec.x + (main_quit.rec.width - MeasureText(main_quit.text, 50)) / 2, main_quit.rec.y + (main_quit.rec.height - 50) / 2, 50, BLUE);
		}
		else if (game_state == PAUSE_MENU)
		{
			DrawRectangleLinesEx((Rectangle) { 400, 100, 800, 700 }, 20, BLACK);
			DrawRectangleRounded(pause_resume.rec, 0.5, 1, BLACK);
			DrawText(pause_resume.text, pause_resume.rec.x + (pause_resume.rec.width - MeasureText(pause_resume.text, 50)) / 2, pause_resume.rec.y + (pause_resume.rec.height - 50) / 2, 50, YELLOW);
			DrawRectangleRounded(pause_mainmenu.rec, 0.5, 1, BLACK);
			DrawText(pause_mainmenu.text, pause_mainmenu.rec.x + (pause_mainmenu.rec.width - MeasureText(pause_mainmenu.text, 50)) / 2, pause_mainmenu.rec.y + (pause_mainmenu.rec.height - 50) / 2, 50, BLUE);
			DrawRectangleRounded(pause_quit.rec, 0.5, 1, BLACK);
			DrawText(pause_quit.text, pause_quit.rec.x + (pause_quit.rec.width - MeasureText(pause_quit.text, 50)) / 2, pause_quit.rec.y + (pause_quit.rec.height - 50) / 2, 50, RED);
		}
		else if (game_state == GAMEOVER_MENU)
		{
			DrawRectangleLinesEx((Rectangle) { 400, 100, 800, 700 }, 20, BLACK);
			DrawText("YOU DIED", 800 - MeasureText("YOU DIED", 100) / 2, 175, 100, RED);
			DrawRectangleRounded(gameover_retry.rec, 0.5, 1, BLACK);
			DrawText(gameover_retry.text, gameover_retry.rec.x + (gameover_retry.rec.width - MeasureText(gameover_retry.text, 50)) / 2, gameover_retry.rec.y + (gameover_retry.rec.height - 50) / 2, 50, YELLOW);
			DrawRectangleRounded(gameover_mainmenu.rec, 0.5, 1, BLACK);
			DrawText(gameover_mainmenu.text, gameover_mainmenu.rec.x + (gameover_mainmenu.rec.width - MeasureText(gameover_mainmenu.text, 50)) / 2, gameover_mainmenu.rec.y + (gameover_mainmenu.rec.height - 50) / 2, 50, BLUE);
			DrawRectangleRounded(gameover_quit.rec, 0.5, 1, BLACK);
			DrawText(gameover_quit.text, gameover_quit.rec.x + (gameover_quit.rec.width - MeasureText(gameover_quit.text, 50)) / 2, gameover_quit.rec.y + (gameover_quit.rec.height - 50) / 2, 50, RED);
		}
		
		// end the frame and get ready for the next one  (display frame, poll input, etc...)
		EndDrawing();
	}

	// cleanup
	// unload our texture so it can be cleaned up
	UnloadTexture(texture_background);
	UnloadTexture(texture_player_idle);
	UnloadTexture(texture_player_run);
	UnloadTexture(texture_player_dead);
	UnloadTexture(texture_platform_long);
	UnloadTexture(texture_platform_short);
	UnloadTexture(texture_wall);
	UnloadTexture(texture_spike);
	UnloadTexture(texture_crystal);
	UnloadTexture(texture_button);
	UnloadTexture(texture_laser);

	// unload audio
	UnloadMusicStream(audio_ingame_music);
	UnloadMusicStream(audio_mainmenu_music);
	UnloadMusicStream(audio_pausemenu_music);
	UnloadMusicStream(audio_gameover_music);
	UnloadSound(audio_jump);
	UnloadSound(audio_dash);
	UnloadSound(audio_run);
	UnloadSound(audio_dash_crystal);
	UnloadSound(audio_button);
	UnloadSound(audio_gameover_laser);
	UnloadSound(audio_gameover_spike);
	UnloadSound(audio_gameover_fall);

	// destroy the window and cleanup the OpenGL context
	CloseAudioDevice();
	CloseWindow();
	return 0;
}
