#ifndef CHATROOM_H
#define CHATROOM_H

/* Standard libraries used for networking, file handling and threads */
#include <stdint.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <stdbool.h>
#include <unistd.h>
#include <stdlib.h>
#include <pthread.h>

/* ================= CONFIG ================= */

/* Server port number */
#define PORT 6969

/* Server IP address (localhost for testing) */
#define SERVER_IP_ADDRESS "127.0.0.1"

/* Return status macros */
#define SUCCESS 1
#define FAILURE 0


/* ================= OPCODES ================= */

/* Enum for different operations between client and server */
typedef enum
{
    SIGNUP = 1,        // Create new account
    LOGIN = 2,         // Login to chat system
    ACK = 3,           // Acknowledgement packet
    DATA = 4,          // Data message packet
    USER_ONLINE = 5,   // Notify user is online
    GROUP_CHAT = 6,    // Group chat message
    USER_OFFLINE = 7,  // Notify user is offline
    SINGLE_CHAT = 8,   // Private chat between two users
    LOGOUT = 9,        // Logout from chat system
} chat_opcode;


/* ================= PACKET ================= */

/* Packet structure used for communication between client and server */
typedef struct
{
    uint16_t opcode;   // Operation code
    int stop;          // Control variable to stop operations if needed

    /* Union used to store different packet data types */
    union
    {
        struct
        {
            char msg[20];   // Chat message
        } msg_packet;

        struct
        {
            int status;     // ACK status (success or failure)
        } ack_packet;

    } body;

    /* User login/signup information */
    struct
    {
        char name[20];       // Username
        char password[20];   // Password
    } user_info;

    /* Sender information */
    struct
    {
        char name[20];       // Sender username
    } sender_info;

} chat_packet;


/* ================= CLIENT STRUCT ================= */

/* Client structure to store socket and server details */
typedef struct
{
    int sockfd;                    // Client socket file descriptor
    struct sockaddr_in server_addr; // Server address structure
    socklen_t server_len;          // Length of server address
} chat_client_t;


/* ================= SERVER STRUCTS ================= */

/* Linked list structure to store online users */
struct online_user
{
    char username[20];            // Username of online user
    int sockfd;                   // Socket descriptor of user
    struct online_user *next;     // Pointer to next online user
};

/* Structure to store registered user credentials */
struct user
{
    char name[20];                // Username
    char password[20];            // Password
};


/* ================= SERVER SIDE FUNCTIONS ================= */

/* Extract all registered users from storage */
void extract_users();

/* Create server socket and establish connection */
void connection(struct sockaddr_in *my_addr, struct sockaddr_in *client_addr);

/* Perform operations based on received packet */
void server_operation(chat_packet *packet, int client_fd);

/* Thread function to handle each client */
void *client_handler(void *arg);

/* Handle signup request from client */
void signup(int client_fd, chat_packet *packet);

/* Check if username already exists */
int check_for_user(char *name);

/* Remove user from online list */
void remove_user(int client_fd);

/* Validate username and password during login */
int validate_credentials(char *name, char *password);

/* Check if user is currently online */
int is_user_online(char *name);

/* Insert user into online users linked list */
void insert_at_first(struct online_user **head, char *name, int sock_fd);

/* Handle login operation */
void login(int client_fd, chat_packet *packet);

/* Add new user to database/file */
void add_user(char *name, char *password);

/* Send message to all connected users (group chat) */
void send_to_all(char *msg,char *username);

/* Handle private chat between two users */
void single_chat_server(chat_packet *packet,int client_fd);


/* ================= CLIENT SIDE FUNCTIONS ================= */

/* Send packet from client to server */
void send_to_server(chat_client_t *client, chat_packet *packet);

/* Client signup function */
void sign_up(chat_client_t *client, chat_packet *packet);

/* Display menu options to client */
void option_menu(chat_client_t *client);

/* Establish connection with server */
void connection_client(chat_client_t *client);

/* Receive packet from server */
void recv_from_server(chat_client_t *client, chat_packet *result);

/* Client login function */
void login_client(chat_client_t *client, chat_packet *packet);

/* Thread function to receive messages continuously */
void *receive_handler(void *arg);

/* Options available after login */
void login_options(chat_client_t *client, chat_packet *packet);

/* Send group chat message */
void group_chat(chat_client_t *client, chat_packet *packet);

/* Send private message to a single user */
void single_chat(chat_client_t *client, chat_packet *packet);

#endif