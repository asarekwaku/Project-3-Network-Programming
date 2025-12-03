#include "server.h"

#define DEFAULT_ROOM "Lobby"

// USE THESE LOCKS AND COUNTER TO SYNCHRONIZE
extern int numReaders;
extern pthread_mutex_t rw_lock;
extern pthread_mutex_t mutex;

extern struct node *head;
extern struct room *rooms_head;
extern struct dm   *dm_head;

extern const char *server_MOTD;

char *trimwhitespace(char *str) {
    char *end;

    // Trim leading space
    while (isspace((unsigned char)*str)) str++;

    if (*str == 0)  // All spaces?
        return str;

    // Trim trailing space
    end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) end--;

    // Write new null terminator character
    end[1] = '\0';

    return str;
}

// helper: acquire read lock
static void start_read() {
    pthread_mutex_lock(&mutex);
    numReaders++;
    if (numReaders == 1) {
        pthread_mutex_lock(&rw_lock);
    }
    pthread_mutex_unlock(&mutex);
}

// helper: release read lock
static void end_read() {
    pthread_mutex_lock(&mutex);
    numReaders--;
    if (numReaders == 0) {
        pthread_mutex_unlock(&rw_lock);
    }
    pthread_mutex_unlock(&mutex);
}

// determine if recipient should get sender's message
static int should_receive(struct node *sender, struct node *recipient) {
    if (!sender || !recipient) return 0;
    if (sender == recipient) return 0;

    if (usersShareRoom(rooms_head, sender, recipient)) return 1;
    if (areConnected(dm_head, sender, recipient)) return 1;

    return 0;
}

void *client_receive(void *ptr) {
    int client = *(int *)ptr; // socket

    int received, i;
    char buffer[MAXBUFF], sbuffer[MAXBUFF];  // data buffer
    char tmpbuf[MAXBUFF];                    // temp buffer
    char cmd[MAXBUFF];
    char username[20];
    char *arguments[80];

    struct node *currentUser;

    send(client, server_MOTD, strlen(server_MOTD), 0); // Send MOTD

    // Creating the guest user name
    sprintf(username, "guest%d", client);

    // Insert user and add to Lobby under write lock
    pthread_mutex_lock(&rw_lock);
    head = insertFirstU(head, client, username);

    // ensure Lobby exists and add user
    rooms_head = createRoom(rooms_head, DEFAULT_ROOM);
    struct node *me = findUBySocket(head, client);
    addUserToRoom(rooms_head, me, DEFAULT_ROOM);
    pthread_mutex_unlock(&rw_lock);

    while (1) {

        if ((received = read(client, buffer, MAXBUFF - 1)) > 0) {

            buffer[received] = '\0';
            strcpy(cmd, buffer);
            strcpy(sbuffer, buffer);

            /////////////////////////////////////////////////////
            // we got some data from a client
            // 1. Tokenize the input in cmd (split it on whitespace)
            /////////////////////////////////////////////////////

            arguments[0] = strtok(cmd, delimiters);
            if (arguments[0] == NULL) {
                // empty line, just re-prompt
                sprintf(buffer, "\nchat>");
                send(client, buffer, strlen(buffer), 0);
                memset(buffer, 0, sizeof(buffer));
                continue;
            }

            i = 0;
            while (arguments[i] != NULL && i < 79) {
                arguments[i] = trimwhitespace(arguments[i]);
                i++;
                arguments[i] = strtok(NULL, delimiters);
            }

            // Arg[0] = command
            // Arg[1] = user or room (may be NULL)

            /////////////////////////////////////////////////////
            // 2. Execute command
            /////////////////////////////////////////////////////

            if (strcmp(arguments[0], "create") == 0) {
                if (arguments[1] == NULL) {
                    sprintf(buffer, "Usage: create <room>\nchat>");
                    send(client, buffer, strlen(buffer), 0);
                } else {
                    printf("create room: %s\n", arguments[1]);

                    pthread_mutex_lock(&rw_lock);
                    rooms_head = createRoom(rooms_head, arguments[1]);
                    pthread_mutex_unlock(&rw_lock);

                    sprintf(buffer, "Room '%s' created (or already exists).\nchat>", arguments[1]);
                    send(client, buffer, strlen(buffer), 0);
                }
            } else if (strcmp(arguments[0], "join") == 0) {
                if (arguments[1] == NULL) {
                    sprintf(buffer, "Usage: join <room>\nchat>");
                    send(client, buffer, strlen(buffer), 0);
                } else {
                    printf("join room: %s\n", arguments[1]);

                    pthread_mutex_lock(&rw_lock);
                    struct node *u = findUBySocket(head, client);
                    struct room *r = findRoom(rooms_head, arguments[1]);
                    if (!r) {
                        sprintf(buffer, "No such room '%s'. Create it first.\nchat>", arguments[1]);
                    } else {
                        addUserToRoom(rooms_head, u, arguments[1]);
                        sprintf(buffer, "Joined room '%s'.\nchat>", arguments[1]);
                    }
                    pthread_mutex_unlock(&rw_lock);

                    send(client, buffer, strlen(buffer), 0);
                }
            } else if (strcmp(arguments[0], "leave") == 0) {
                if (arguments[1] == NULL) {
                    sprintf(buffer, "Usage: leave <room>\nchat>");
                    send(client, buffer, strlen(buffer), 0);
                } else {
                    printf("leave room: %s\n", arguments[1]);

                    pthread_mutex_lock(&rw_lock);
                    struct node *u = findUBySocket(head, client);
                    int ok = removeUserFromRoom(rooms_head, u, arguments[1]);
                    if (ok) {
                        sprintf(buffer, "Left room '%s'.\nchat>", arguments[1]);
                    } else {
                        sprintf(buffer, "You are not in room '%s'.\nchat>", arguments[1]);
                    }
                    pthread_mutex_unlock(&rw_lock);

                    send(client, buffer, strlen(buffer), 0);
                }
            } else if (strcmp(arguments[0], "connect") == 0) {
                if (arguments[1] == NULL) {
                    sprintf(buffer, "Usage: connect <user>\nchat>");
                    send(client, buffer, strlen(buffer), 0);
                } else {
                    printf("connect to user: %s \n", arguments[1]);

                    pthread_mutex_lock(&rw_lock);
                    struct node *u_from = findUBySocket(head, client);
                    struct node *u_to   = findU(head, arguments[1]);
                    if (!u_to) {
                        sprintf(buffer, "No such user '%s'.\nchat>", arguments[1]);
                    } else {
                        dm_head = connectUsers(dm_head, u_from, u_to);
                        sprintf(buffer, "Connected to '%s'.\nchat>", arguments[1]);
                    }
                    pthread_mutex_unlock(&rw_lock);

                    send(client, buffer, strlen(buffer), 0);
                }
            } else if (strcmp(arguments[0], "disconnect") == 0) {
                if (arguments[1] == NULL) {
                    sprintf(buffer, "Usage: disconnect <user>\nchat>");
                    send(client, buffer, strlen(buffer), 0);
                } else {
                    printf("disconnect from user: %s\n", arguments[1]);

                    pthread_mutex_lock(&rw_lock);
                    struct node *u_from = findUBySocket(head, client);
                    struct node *u_to   = findU(head, arguments[1]);
                    if (!u_to) {
                        sprintf(buffer, "No such user '%s'.\nchat>", arguments[1]);
                    } else {
                        dm_head = disconnectUsers(dm_head, u_from, u_to);
                        sprintf(buffer, "Disconnected from '%s'.\nchat>", arguments[1]);
                    }
                    pthread_mutex_unlock(&rw_lock);

                    send(client, buffer, strlen(buffer), 0);
                }
            } else if (strcmp(arguments[0], "rooms") == 0) {
                printf("List all the rooms\n");

                start_read();
                char listbuf[MAXBUFF];
                roomsToString(rooms_head, listbuf, sizeof(listbuf));
                end_read();

                snprintf(buffer, sizeof(buffer), "%s\nchat>", listbuf);
                send(client, buffer, strlen(buffer), 0);
            } else if (strcmp(arguments[0], "users") == 0) {
                printf("List all the users\n");

                start_read();
                char listbuf[MAXBUFF];
                usersToString(head, listbuf, sizeof(listbuf));
                end_read();

                snprintf(buffer, sizeof(buffer), "%s\nchat>", listbuf);
                send(client, buffer, strlen(buffer), 0);
            } else if (strcmp(arguments[0], "login") == 0) {
                if (arguments[1] == NULL) {
                    sprintf(buffer, "Usage: login <username>\nchat>");
                    send(client, buffer, strlen(buffer), 0);
                } else {
                    pthread_mutex_lock(&rw_lock);

                    struct node *u = findUBySocket(head, client);
                    if (!u) {
                        sprintf(buffer, "Error: user not found.\nchat>");
                    } else if (findU(head, arguments[1]) != NULL) {
                        sprintf(buffer, "Username '%s' already in use.\nchat>", arguments[1]);
                    } else {
                        strncpy(u->username, arguments[1], USERNAME_LEN - 1);
                        u->username[USERNAME_LEN - 1] = '\0';
                        sprintf(buffer, "You are now known as '%s'.\nchat>", u->username);
                    }

                    pthread_mutex_unlock(&rw_lock);

                    send(client, buffer, strlen(buffer), 0);
                }
            } else if (strcmp(arguments[0], "help") == 0) {
                sprintf(buffer,
                        "login <username> - \"login with username\" \n"
                        "create <room> - \"create a room\" \n"
                        "join <room> - \"join a room\" \n"
                        "leave <room> - \"leave a room\" \n"
                        "users - \"list all users\" \n"
                        "rooms -  \"list all rooms\" \n"
                        "connect <user> - \"connect to user\" \n"
                        "disconnect <user> - \"disconnect to user\" \n"
                        "exit or logout - \"exit chat\" \n");
                send(client, buffer, strlen(buffer), 0);
                sprintf(buffer, "\nchat>");
                send(client, buffer, strlen(buffer), 0);
            } else if (strcmp(arguments[0], "exit") == 0 ||
                       strcmp(arguments[0], "logout") == 0) {

                // Remove the initiating user from all rooms and direct connections,
                // then close the socket descriptor.

                pthread_mutex_lock(&rw_lock);

                struct node *u = findUBySocket(head, client);
                if (u) {
                    removeUserFromAllRooms(rooms_head, u);
                    removeUserFromDMs(dm_head, u);
                    head = deleteUBySocket(head, client);
                }

                pthread_mutex_unlock(&rw_lock);

                close(client);
                break;
            } else {
                /////////////////////////////////////////////////////////////
                // 3. sending a message
                //
                // send a message in the following format followed by the prompt chat>
                // ::[userfrom]> <message>
                /////////////////////////////////////////////////////////////

                start_read();
                struct node *sender = findUBySocket(head, client);
                const char *senderName = sender ? sender->username : "unknown";

                snprintf(tmpbuf, sizeof(tmpbuf), "\n::%s> %s\nchat>", senderName, sbuffer);
                strncpy(sbuffer, tmpbuf, sizeof(sbuffer) - 1);
                sbuffer[sizeof(sbuffer) - 1] = '\0';

                currentUser = head;
                while (currentUser != NULL) {
                    if (should_receive(sender, currentUser)) {
                        send(currentUser->socket, sbuffer, strlen(sbuffer), 0);
                    }
                    currentUser = currentUser->next;
                }
                end_read();
            }

            memset(buffer, 0, sizeof(buffer));
        } else { // received <= 0: client disconnected
            pthread_mutex_lock(&rw_lock);
            struct node *u = findUBySocket(head, client);
            if (u) {
                removeUserFromAllRooms(rooms_head, u);
                removeUserFromDMs(dm_head, u);
                head = deleteUBySocket(head, client);
            }
            pthread_mutex_unlock(&rw_lock);
            close(client);
            break;
        }
    }

    return NULL;
}
