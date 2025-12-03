#ifndef LIST_H
#define LIST_H

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#define USERNAME_LEN 30
#define ROOM_NAME_LEN 30

// ========== USER LIST ==========

struct node {
    char username[USERNAME_LEN];
    int socket;
    struct node *next;
};

// ========== ROOM / MEMBERSHIP ==========

struct room_member {
    struct node *user;
    struct room_member *next;
};

struct room {
    char name[ROOM_NAME_LEN];
    struct room_member *members;
    struct room *next;
};

// ========== DIRECT CONNECTIONS (DMs) ==========

struct dm {
    struct node *u1;
    struct node *u2;
    struct dm *next;
};

/////////////////// USERLIST //////////////////////////

// insert node at the first location
struct node* insertFirstU(struct node *head, int socket, char *username);

// find a node with given username
struct node* findU(struct node *head, char* username);

// find a node with given socket
struct node* findUBySocket(struct node *head, int socket);

// delete a user by socket, return new head
struct node* deleteUBySocket(struct node *head, int socket);

// turn user list into a text buffer
void usersToString(struct node *head, char *buffer, size_t maxlen);

/////////////////// ROOMS //////////////////////////

// create a room (if not exists) and return (possibly new) head
struct room* createRoom(struct room *head, const char *roomName);

// find room by name
struct room* findRoom(struct room *head, const char *roomName);

// add user to room, return 1 on success, 0 if room not found / already member
int addUserToRoom(struct room *head, struct node *user, const char *roomName);

// remove user from specific room, return 1 on success, 0 otherwise
int removeUserFromRoom(struct room *head, struct node *user, const char *roomName);

// remove user from all rooms
void removeUserFromAllRooms(struct room *head, struct node *user);

// return 1 if two users share at least one room
int usersShareRoom(struct room *head, struct node *u1, struct node *u2);

// turn room list into a text buffer
void roomsToString(struct room *head, char *buffer, size_t maxlen);

/////////////////// DIRECT CONNECTIONS (DMs) //////////////////////////

// connect two users (both directions logically); returns (possibly new) head
struct dm* connectUsers(struct dm *head, struct node *u1, struct node *u2);

// disconnect two users; returns (possibly new) head
struct dm* disconnectUsers(struct dm *head, struct node *u1, struct node *u2);

// remove all DMs involving given user
void removeUserFromDMs(struct dm *head, struct node *user);

// return 1 if users are directly connected, 0 otherwise
int areConnected(struct dm *head, struct node *u1, struct node *u2);

#endif
