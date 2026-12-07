#ifndef ENTITY_H
#define ENTITY_H

#include "player.h"
struct GameMap;
struct Player;

typedef enum {
    ENT_TREE,
    ENT_BERRY,
    ENT_MONSTER
} EntityType;

typedef struct Entity {
    EntityType type;
    char symbol;
    int x, y;
    int hp, max_hp;
    int attack;
    int drop_item_id;
    int is_alive;
} Entity;

Entity* generateEntities(struct GameMap *game, struct Player *player, int *out_count);
void freeEntities(Entity *entities);
void interactWithEntity(Player *player, Entity *entity, struct GameMap *game);
#endif