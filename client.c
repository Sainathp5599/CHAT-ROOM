#include "header.h"

/* Stores logged-in username */
char username[20];

/* Mode variable used to identify group chat mode */
int mode = 0;

/* ================= MAIN ================= */

int main()
{
    chat_client_t client;

    // Initialize client structure
    memset(&client, 0, sizeof(client));

    // Connect client to server
    connection_client(&client);

    // Show main menu
    option_menu(&client);

    return 0;
}

/* ================= CONNECTION ================= */

/* Create socket and connect to server */
void connection_client(chat_client_t *client)
{
    // Create TCP socket
    client->sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (client->sockfd < 0)
    {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    // Configure server address
    client->server_addr.sin_family = AF_INET;
    client->server_addr.sin_port = htons(PORT);
    client->server_addr.sin_addr.s_addr = inet_addr(SERVER_IP_ADDRESS);

    // Connect to server
    if (connect(client->sockfd,
                (struct sockaddr *)&client->server_addr,
                sizeof(client->server_addr)) < 0)
    {
        perror("Connection failed");
        exit(EXIT_FAILURE);
    }

    printf("\n=====================================\n");
    printf("     CONNECTED TO CHAT SERVER\n");
    printf("=====================================\n\n");
}

/* ================= MAIN MENU ================= */

/* Display login / signup menu */
void option_menu(chat_client_t *client)
{
    int opt;
    chat_packet packet;

    while (1)
    {
        printf("\n=========== MAIN MENU ===========\n");
        printf("1. LOGIN\n");
        printf("2. SIGNUP\n");
        printf("3. EXIT\n");
        printf("Choose option: ");

        scanf("%d", &opt);
        getchar(); // remove newline from input buffer

        memset(&packet, 0, sizeof(packet));

        switch (opt)
        {
        case 1:
            login_client(client, &packet);
            break;

        case 2:
            sign_up(client, &packet);
            break;

        case 3:
            printf("\nThank you for using Chat App 👋\n");
            close(client->sockfd);
            exit(0);

        default:
            printf("Invalid option! Try again.\n");
        }
    }
}

/* ================= SIGNUP ================= */

/* Send signup request to server */
void sign_up(chat_client_t *client, chat_packet *packet)
{
    chat_packet result;
    memset(&result, 0, sizeof(result));

    printf("\n------ SIGN UP ------\n");

    // Read username
    printf("Enter Username : ");
    scanf("%19s", packet->user_info.name);

    // Read password
    printf("Enter Password : ");
    scanf("%19s", packet->user_info.password);
    getchar();

    packet->opcode = SIGNUP;

    // Send signup packet
    send_to_server(client, packet);

    // Receive response
    recv_from_server(client, &result);

    if (result.body.ack_packet.status == SUCCESS)
        printf("\n✅ Signup Successful!\n");
    else
        printf("\n❌ User Already Exists!\n");
}

/* ================= LOGIN ================= */

/* Send login request to server */
void login_client(chat_client_t *client, chat_packet *packet)
{
    chat_packet result;
    memset(&result, 0, sizeof(result));

    printf("\n------ LOGIN ------\n");

    // Enter username
    printf("Enter Username : ");
    scanf("%19s", packet->user_info.name);

    // Enter password
    printf("Enter Password : ");
    scanf("%19s", packet->user_info.password);
    getchar();

    packet->opcode = LOGIN;

    // Send login request
    send_to_server(client, packet);

    // Receive login response
    recv_from_server(client, &result);

    if (result.body.ack_packet.status == SUCCESS)
    {
        // Store logged-in username
        strncpy(username, packet->user_info.name, sizeof(username) - 1);

        printf("\n=====================================\n");
        printf("      LOGIN SUCCESSFUL 🎉\n");
        printf("=====================================\n");

        printf("\nOnline Users:\n");

        // Receive list of online users
        while (1)
        {
            memset(&result, 0, sizeof(result));
            recv_from_server(client, &result);

            if (result.stop == 1)
                break;

            printf(" - %s\n", result.user_info.name);
        }

        // Start receive thread to listen messages
        pthread_t recv_thread;
        pthread_create(&recv_thread, NULL, receive_handler, client);
        pthread_detach(recv_thread);

        // Show dashboard menu
        login_options(client, packet);
    }
    else
    {
        printf("\n❌ Invalid Username or Password\n");
    }
}

/* ================= LOGIN OPTIONS ================= */

/* Menu after login */
void login_options(chat_client_t *client, chat_packet *packet)
{
    int opt;

    while (1)
    {
        printf("\n=========== DASHBOARD ===========\n");
        printf("1. Single Chat\n");
        printf("2. Group Chat\n");
        printf("3. Logout\n");
        printf("Choose option: ");

        scanf("%d", &opt);
        getchar();

        switch (opt)
        {
        case 1:
            single_chat(client, packet);
            break;

        case 2:
            mode = 1;
            group_chat(client, packet);
            mode = 0;
            break;

        case 3:
        {
            // Send logout request
            memset(packet, 0, sizeof(chat_packet));

            packet->opcode = LOGOUT;
            strncpy(packet->user_info.name, username,
                    sizeof(packet->user_info.name) - 1);

            send_to_server(client, packet);

            printf("\nLogged out successfully.\n");
            return;
        }

        default:
            printf("Invalid option!\n");
        }
    }
}

/* ================= GROUP CHAT ================= */

/* Send message to all users */
void group_chat(chat_client_t *client, chat_packet *packet)
{
    char msg[100];

    printf("\n------ GROUP CHAT ------\n");

    while (1)
    {
        printf("You: ");
        fflush(stdout);

        if (fgets(msg, sizeof(msg), stdin) == NULL)
            return;

        // Remove newline
        msg[strcspn(msg, "\n")] = '\0';

        // Exit group chat
        if (strcmp(msg, "back") == 0)
            break;

        memset(packet, 0, sizeof(chat_packet));

        packet->opcode = GROUP_CHAT;

        // Copy message and sender name
        strncpy(packet->body.msg_packet.msg, msg, sizeof(packet->body.msg_packet.msg) - 1);
        strncpy(packet->user_info.name, username, sizeof(packet->user_info.name) - 1);

        send_to_server(client, packet);
    }
}

/* ================= SINGLE CHAT ================= */

/* Send private message to a specific user */
void single_chat(chat_client_t *client, chat_packet *packet)
{
    char msg[100];
    char user[20];

    printf("\n------ SINGLE CHAT ------\n");

    while (1)
    {
        printf("Enter Username (or type back): ");
        fgets(user, sizeof(user), stdin);
        user[strcspn(user, "\n")] = '\0';

        if (strcmp(user, "back") == 0)
            return;

        printf("Enter Message: ");
        fgets(msg, sizeof(msg), stdin);
        msg[strcspn(msg, "\n")] = '\0';

        memset(packet, 0, sizeof(chat_packet));

        packet->opcode = SINGLE_CHAT;

        // Sender username
        strncpy(packet->user_info.name, username, sizeof(packet->user_info.name) - 1);

        // Receiver username
        strncpy(packet->sender_info.name, user, sizeof(packet->sender_info.name) - 1);

        // Message
        strncpy(packet->body.msg_packet.msg, msg, sizeof(packet->body.msg_packet.msg) - 1);

        send_to_server(client, packet);

        // Receive ACK
        recv_from_server(client, packet);

        if (packet->body.ack_packet.status == SUCCESS)
            printf("✅ Message Sent\n");
        else
            printf("❌ User Not Found\n");
    }
}

/* ================= RECEIVE THREAD ================= */

/* Thread that continuously receives messages from server */
void *receive_handler(void *arg)
{
    chat_client_t *client = (chat_client_t *)arg;
    chat_packet packet;

    while (1)
    {
        memset(&packet, 0, sizeof(packet));
        recv_from_server(client, &packet);

        if (packet.opcode == USER_ONLINE)
        {
            printf("\n🔔 %s joined the chat\n", packet.user_info.name);
        }
        else if (packet.opcode == GROUP_CHAT)
        {
            printf("\n[GROUP] %s: %s\n",
                   packet.user_info.name,
                   packet.body.msg_packet.msg);
        }
        else if (packet.opcode == SINGLE_CHAT)
        {
            printf("\n[PRIVATE] %s: %s\n",
                   packet.user_info.name,
                   packet.body.msg_packet.msg);
        }
        else if (packet.opcode == USER_OFFLINE)
        {
            printf("\n⚫ %s went offline\n", packet.user_info.name);
        }
    }

    return NULL;
}

/* ================= SEND ================= */

/* Send complete packet to server */
void send_to_server(chat_client_t *client, chat_packet *packet)
{
    int total = 0;

    while (total < sizeof(chat_packet))
    {
        int n = send(client->sockfd,
                     ((char *)packet) + total,
                     sizeof(chat_packet) - total,
                     0);

        if (n <= 0)
        {
            perror("Send failed");
            exit(EXIT_FAILURE);
        }

        total += n;
    }
}

/* ================= RECEIVE ================= */

/* Receive complete packet from server */
void recv_from_server(chat_client_t *client, chat_packet *result)
{
    int total = 0;

    while (total < sizeof(chat_packet))
    {
        int n = recv(client->sockfd,
                     ((char *)result) + total,
                     sizeof(chat_packet) - total,
                     0);

        if (n <= 0)
        {
            printf("\nServer disconnected.\n");
            close(client->sockfd);
            exit(EXIT_FAILURE);
        }

        total += n;
    }
}