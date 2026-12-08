#ifndef ENTITY_H
#define ENTITY_H

#include "player.h"
struct GameMap;
struct Player;

typedef enum {
    ENT_TREE,
    ENT_ROCK,
    ENT_BERRY,
    ENT_MONSTER,
    ENT_BOSS
} EntityType;

typedef struct Entity {
    EntityType type;
    char symbol;
    int x, y;
    int hp, max_hp;
    int attack;
    int defense;
    int drop_item_id;
    int is_alive;
} Entity;

Entity* generateEntities(struct GameMap *game, struct Player *player, int *out_count);
void freeEntities(Entity *entities);
void interactWithEntity(Player *player, Entity *entity, struct GameMap *game, char *last_event);
void updateEntities(struct GameMap *game, Player *player, char *last_event);
#endif