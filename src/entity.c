#include <stdio.h>
#include <stdlib.h>
#include "entity.h"
#include "map.h" 
#include "player.h"
#include <string.h>

const char* getEntityName(EntityType type) {
    switch(type) {
        case ENT_TREE: return "Дерево";
        case ENT_BERRY: return "Куст с ягодами";
        case ENT_ROCK: return "Камень";
        case ENT_MONSTER: return "Волк";
        case ENT_BOSS: return "Леший";
        default: return "Неизвестно";
    }
}

Entity* generateEntities(struct GameMap *game, struct Player *player, int *out_count) {
    int area = game->width * game->height;
    int count = area / 5;
    if (count < 5) count = 5;
    int is_boss_level = (game->is_cave == 0 && game->distance > 0 && (game->distance + 1) % 3 == 0);

    Entity *entities = (Entity*)malloc(count * sizeof(Entity));
    if (entities == NULL) {
        printf("Ошибка выделения памяти под сущности!\n");
        *out_count = 0;
        return NULL;
    }

    int placed = 0;
    if (is_boss_level) {
        for (int y = 0; y < game->height; y++) {
            for (int x = 0; x < game->width; x++) {
                if (game->map[y][x] == 'O') {
                    game->map[y][x] = 'X';
                }
            }
        }

        int bx, by;
        do {
            bx = rand() % (game->width - 2) + 1;
            by = rand() % (game->height - 2) + 1;
        } while (game->map[by][bx] != '.');

        Entity boss;
        boss.type = ENT_BOSS;
        boss.symbol = 'L';
        boss.x = bx; 
        boss.y = by;
        boss.hp = 5 + (game->distance * 10);
        boss.max_hp = boss.hp;
        boss.attack = (3 + game->distance) * 3;
        boss.defense = 0;
        boss.is_alive = 1;
        
        entities[placed] = boss;
        placed++;
        game->map[by][bx] = 'L';
    }
    while (placed < count) {
        int rx = rand() % (game->width - 2) + 1;
        int ry = rand() % (game->height - 2) + 1;

        if (game->map[ry][rx] != '.') continue;

        Entity e;
        e.x = rx;
        e.y = ry;
        e.is_alive = 1;

        int type_roll = rand() % 100;
        if (game->is_cave == 1) {
            e.type = ENT_ROCK;
            e.symbol = 'R';
            e.hp = 10 + (game->distance * 2);
            e.max_hp = e.hp;
            e.attack = 0;
            e.drop_item_id = ITEM_STONE;
        } 
        
        else {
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
                e.defense = 0 + game->distance;
                e.drop_item_id = ITEM_MEAT;
            }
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

void interactWithEntity(Player *player, Entity *entity, struct GameMap *game, char *last_event) {
    player->stamina -= 2;
    if (player->stamina < 0) player->stamina = 0;

    if (entity->type == ENT_TREE || entity->type == ENT_BERRY || entity->type == ENT_ROCK) {
        entity->hp -= player->attack;
        
        if (entity->hp <= 0) {
            entity->is_alive = 0;
            game->map[entity->y][entity->x] = '.';
            player->resources_gathered++;
            
            int slot = -1;
            for (int i = 0; i < INV_SIZE; i++) {
                if (player->inventory[i] == ITEM_EMPTY) { slot = i; break; }
            }
            if (slot != -1) {
                player->inventory[slot] = entity->drop_item_id;
                sprintf(last_event, "Вы добыли %s и положили в рюкзак!", getEntityName(entity->type));
            } else {
                sprintf(last_event, "Вы добыли %s, но РЮКЗАК ПОЛОН!", getEntityName(entity->type));
            }
        } else {
            sprintf(last_event, "Вы ударили %s. Осталось: %d/%d", getEntityName(entity->type), entity->hp, entity->max_hp);
        }
    }
    else if (entity->type == ENT_MONSTER || entity->type == ENT_BOSS) {
        int player_damage = player->attack - (entity->defense / 2);
        if (player_damage < 1) player_damage = 1;
        entity->hp -= player_damage;
        
        if (entity->hp <= 0) {
            entity->is_alive = 0;
            game->map[entity->y][entity->x] = '.';
            player->monsters_killed++;
            
            if (entity->type == ENT_BOSS) {
                player->gold += 100;
                sprintf(last_event, "ВЫ ПОБЕДИЛИ БОССА! +100 золота, пещера открыта!");
                
                for (int y = 0; y < game->height; y++) {
                    for (int x = 0; x < game->width; x++) {
                        if (game->map[y][x] == 'X') game->map[y][x] = 'O';
                    }
                }
            } else {
                sprintf(last_event, "Вы победили монстра!");
            }
            
            int slot = -1;
            for (int i = 0; i < INV_SIZE; i++) {
                if (player->inventory[i] == ITEM_EMPTY) { slot = i; break; }
            }
            if (slot != -1) {
                player->inventory[slot] = entity->drop_item_id;
            }
        } else {
            sprintf(last_event, "Вы ударили %s на %d урона (HP: %d/%d)",getEntityName(entity->type), player_damage, entity->hp, entity->max_hp);
        }
    }
}
void updateEntities(struct GameMap *game, Player *player, char *last_event) {
    for (int i = 0; i < game->entity_count; i++) {
        Entity *e = &game->entities[i];
        if (!e->is_alive) continue;

        if (e->type == ENT_MONSTER || e->type == ENT_BOSS) {
            int dx = abs(e->x - player->x);
            int dy = abs(e->y - player->y);
            
            if ((dx == 1 && dy == 0) || (dx == 0 && dy == 1)) {
                int dmg = e->attack - (player->defense / 2);
                if (dmg < 1) dmg = 1;
                player->hp -= dmg;

                char temp[64];
                sprintf(temp, " [%s ударил вас на %d!]", getEntityName(e->type), dmg);
                strcat(last_event, temp);
            } else {
                int dir = rand() % 4;
                int nx = e->x, ny = e->y;
                if (dir == 0) ny--; else if (dir == 1) ny++; else if (dir == 2) nx--; else if (dir == 3) nx++;

                if (nx > 0 && nx < game->width - 1 && ny > 0 && ny < game->height - 1) {
                    if (game->map[ny][nx] == '.') {
                        game->map[e->y][e->x] = '.';
                        e->x = nx; e->y = ny;
                        game->map[e->y][e->x] = e->symbol;
                    }
                }
            }
        }
    }
}