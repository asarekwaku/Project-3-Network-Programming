#include "list.h"

// ========== USER LIST IMPLEMENTATION ==========

// insert link at the first location
struct node* insertFirstU(struct node *head, int socket, char *username) {

    if (findU(head, username) == NULL) {

        // create a link
        struct node *link = (struct node*) malloc(sizeof(struct node));
        if (!link) {
            perror("malloc");
            return head;
        }

        link->socket = socket;
        strncpy(link->username, username, USERNAME_LEN - 1);
        link->username[USERNAME_LEN - 1] = '\0';

        // point it to old first node
        link->next = head;

        // point first to new first node
        head = link;
    } else {
        printf("Duplicate username: %s\n", username);
    }
    return head;
}

// find a link with given user
struct node* findU(struct node *head, char* username) {

    // start from the first link
    struct node* current = head;

    // if list is empty
    if (head == NULL) {
        return NULL;
    }

    // navigate through list
    while (current != NULL && strcmp(current->username, username) != 0) {

        // if it is last node
        if (current->next == NULL) {
            return NULL;
        } else {
            // go to next link
            current = current->next;
        }
    }

    // if username found, return the current Link
    return current;
}

struct node* findUBySocket(struct node *head, int socket) {
    struct node *current = head;
    while (current != NULL) {
        if (current->socket == socket) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

struct node* deleteUBySocket(struct node *head, int socket) {
    struct node *current = head;
    struct node *prev = NULL;

    while (current != NULL && current->socket != socket) {
        prev = current;
        current = current->next;
    }

    if (!current) {
        return head; // not found
    }

    if (!prev) {
        head = current->next; // deleting head
    } else {
        prev->next = current->next;
    }

    free(current);
    return head;
}

void usersToString(struct node *head, char *buffer, size_t maxlen) {
    buffer[0] = '\0';
    strncat(buffer, "Users:\n", maxlen - strlen(buffer) - 1);

    struct node *current = head;
    if (!current) {
        strncat(buffer, "  (no users)\n", maxlen - strlen(buffer) - 1);
        return;
    }

    while (current != NULL) {
        char line[80];
        snprintf(line, sizeof(line), "  %s\n", current->username);
        if (strlen(buffer) + strlen(line) + 1 >= maxlen) {
            break;
        }
        strncat(buffer, line, maxlen - strlen(buffer) - 1);
        current = current->next;
    }
}

// ========== ROOM IMPLEMENTATION ==========

static int isUserInRoomStruct(struct room *room, struct node *user) {
    struct room_member *m = room->members;
    while (m != NULL) {
        if (m->user == user) {
            return 1;
        }
        m = m->next;
    }
    return 0;
}

struct room* createRoom(struct room *head, const char *roomName) {
    if (findRoom(head, roomName) != NULL) {
        return head; // already exists
    }

    struct room *r = (struct room*) malloc(sizeof(struct room));
    if (!r) {
        perror("malloc");
        return head;
    }

    strncpy(r->name, roomName, ROOM_NAME_LEN - 1);
    r->name[ROOM_NAME_LEN - 1] = '\0';
    r->members = NULL;
    r->next = head;

    return r;
}

struct room* findRoom(struct room *head, const char *roomName) {
    struct room *current = head;
    while (current != NULL) {
        if (strcmp(current->name, roomName) == 0) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

int addUserToRoom(struct room *head, struct node *user, const char *roomName) {
    if (!user) return 0;

    struct room *room = findRoom(head, roomName);
    if (!room) return 0;

    if (isUserInRoomStruct(room, user)) {
        return 0; // already member
    }

    struct room_member *m = (struct room_member*) malloc(sizeof(struct room_member));
    if (!m) {
        perror("malloc");
        return 0;
    }

    m->user = user;
    m->next = room->members;
    room->members = m;
    return 1;
}

int removeUserFromRoom(struct room *head, struct node *user, const char *roomName) {
    if (!user) return 0;

    struct room *room = findRoom(head, roomName);
    if (!room) return 0;

    struct room_member *curr = room->members;
    struct room_member *prev = NULL;

    while (curr != NULL && curr->user != user) {
        prev = curr;
        curr = curr->next;
    }

    if (!curr) return 0; // not in room

    if (!prev) {
        room->members = curr->next;
    } else {
        prev->next = curr->next;
    }
    free(curr);
    return 1;
}

void removeUserFromAllRooms(struct room *head, struct node *user) {
    if (!user) return;

    struct room *room = head;
    while (room != NULL) {
        struct room_member *curr = room->members;
        struct room_member *prev = NULL;

        while (curr != NULL) {
            if (curr->user == user) {
                struct room_member *tmp = curr;
                if (!prev) {
                    room->members = curr->next;
                } else {
                    prev->next = curr->next;
                }
                curr = curr->next;
                free(tmp);
            } else {
                prev = curr;
                curr = curr->next;
            }
        }

        room = room->next;
    }
}

int usersShareRoom(struct room *head, struct node *u1, struct node *u2) {
    if (!u1 || !u2) return 0;

    struct room *room = head;
    while (room != NULL) {
        int u1In = 0, u2In = 0;
        struct room_member *m = room->members;
        while (m != NULL && !(u1In && u2In)) {
            if (m->user == u1) u1In = 1;
            if (m->user == u2) u2In = 1;
            m = m->next;
        }
        if (u1In && u2In) return 1;
        room = room->next;
    }
    return 0;
}

void roomsToString(struct room *head, char *buffer, size_t maxlen) {
    buffer[0] = '\0';
    strncat(buffer, "Rooms:\n", maxlen - strlen(buffer) - 1);

    struct room *room = head;
    if (!room) {
        strncat(buffer, "  (no rooms)\n", maxlen - strlen(buffer) - 1);
        return;
    }

    while (room != NULL) {
        int count = 0;
        struct room_member *m = room->members;
        while (m != NULL) {
            count++;
            m = m->next;
        }
        char line[128];
        snprintf(line, sizeof(line), "  %s (%d users)\n", room->name, count);
        if (strlen(buffer) + strlen(line) + 1 >= maxlen) break;
        strncat(buffer, line, maxlen - strlen(buffer) - 1);
        room = room->next;
    }
}

// ========== DMs IMPLEMENTATION ==========

int areConnected(struct dm *head, struct node *u1, struct node *u2) {
    if (!u1 || !u2) return 0;

    struct dm *curr = head;
    while (curr != NULL) {
        if ((curr->u1 == u1 && curr->u2 == u2) ||
            (curr->u1 == u2 && curr->u2 == u1)) {
            return 1;
        }
        curr = curr->next;
    }
    return 0;
}

struct dm* connectUsers(struct dm *head, struct node *u1, struct node *u2) {
    if (!u1 || !u2 || u1 == u2) return head;

    if (areConnected(head, u1, u2)) {
        return head; // already connected
    }

    struct dm *d = (struct dm*) malloc(sizeof(struct dm));
    if (!d) {
        perror("malloc");
        return head;
    }

    d->u1 = u1;
    d->u2 = u2;
    d->next = head;
    return d;
}

struct dm* disconnectUsers(struct dm *head, struct node *u1, struct node *u2) {
    if (!u1 || !u2) return head;

    struct dm *curr = head;
    struct dm *prev = NULL;

    while (curr != NULL) {
        if ((curr->u1 == u1 && curr->u2 == u2) ||
            (curr->u1 == u2 && curr->u2 == u1)) {

            if (!prev) {
                head = curr->next;
            } else {
                prev->next = curr->next;
            }
            free(curr);
            return head;
        }
        prev = curr;
        curr = curr->next;
    }
    return head;
}

void removeUserFromDMs(struct dm *head, struct node *user) {
    if (!user) return;

    struct dm *curr = head;
    struct dm *prev = NULL;

    while (curr != NULL) {
        if (curr->u1 == user || curr->u2 == user) {
            struct dm *tmp = curr;
            if (!prev) {
                head = curr->next;
            } else {
                prev->next = curr->next;
            }
            curr = curr->next;
            free(tmp);
        } else {
            prev = curr;
            curr = curr->next;
        }
    }
}
