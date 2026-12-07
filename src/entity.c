#include <stdio.h>
#include <stdlib.h>
#include "entity.h"
#include "map.h" 
#include "player.h"

Entity* generateEntities(struct GameMap *game, struct Player *player, int *out_count) {
    int area = game->width * game->height;
    int count = area / 5;
    if (count < 5) count = 5;

    Entity *entities = (Entity*)malloc(count * sizeof(Entity));
    if (entities == NULL) {
        printf("Ошибка выделения памяти под сущности!\n");
        *out_count = 0;
        return NULL;
    }

    int placed = 0;
    while (placed < count) {
        int rx = rand() % (game->width - 2) + 1;
        int ry = rand() % (game->height - 2) + 1;

        if (game->map[ry][rx] != '.') continue;

        Entity e;
        e.x = rx;
        e.y = ry;
        e.is_alive = 1;

        int type_roll = rand() % 100;

        if (type_roll < 40) {
            e.type = ENT_TREE;
            e.symbol = 'T';
            e.hp = 5 + (game->distance * 2);
            e.max_hp = e.hp;
            e.attack = 0;
            e.drop_item_id = ITEM_WOOD;
        } else if (type_roll < 70) {
            e.type = ENT_BERRY;
            e.symbol = 'B';
            e.hp = 1; 
            e.max_hp = 1;
            e.attack = 0;
            e.drop_item_id = ITEM_BERRY;
        } else {
            e.type = ENT_MONSTER;
            e.symbol = 'M';
            e.hp = 10 + (game->distance);
            e.max_hp = e.hp;
            e.attack = 3 + game->distance;
            e.drop_item_id = ITEM_MEAT;
        }

        entities[placed] = e;
        placed++;
        game->map[ry][rx] = e.symbol;
    }

    *out_count = count;
    return entities;
}

void freeEntities(Entity *entities) {
    if (entities != NULL) {
        printf("Память массива сущностей по адресу %p освобождена\n", (void*)entities);
        free(entities);
    }
}