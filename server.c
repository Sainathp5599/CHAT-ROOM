#include "header.h"

/* Server socket file descriptor */
int sockfd;

/* Linked list head to store online users */
struct online_user *head = NULL;

/* Mutex locks for thread synchronization */
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t online_lock = PTHREAD_MUTEX_INITIALIZER;

/* Array to store registered users */
struct user *users = NULL;
int user_count = 0;

int main()
{
    // Read all registered users from database file
    extract_users();

    // Start server connection
    struct sockaddr_in my_addr, client_addr;
    connection(&my_addr, &client_addr);
}

/* Function to read username and password from database.txt */
void extract_users()
{
    int fd = open("database.txt", O_RDONLY);
    if (fd < 0)
    {
        perror("open");
        return;
    }

    char ch;
    char name[20];
    char password[20];

    int name_index = 0;
    int pass_index = 0;
    int reading_password = 0;

    user_count = 0;
    users = NULL;

    /* Read file character by character */
    while (read(fd, &ch, 1) > 0)
    {
        if (ch == ',')
        {
            name[name_index] = '\0';
            reading_password = 1;
            pass_index = 0;
        }
        else if (ch == '\n')
        {
            password[pass_index] = '\0';

            // allocate memory for new user
            struct user *temp = realloc(users,
                                        (user_count + 1) * sizeof(struct user));
            if (temp == NULL)
            {
                perror("realloc");
                close(fd);
                return;
            }

            users = temp;

            // store username and password
            strncpy(users[user_count].name, name, 19);
            users[user_count].name[19] = '\0';

            strncpy(users[user_count].password, password, 19);
            users[user_count].password[19] = '\0';

            user_count++;

            // reset variables for next user
            name_index = 0;
            pass_index = 0;
            reading_password = 0;
        }
        else
        {
            // store username characters
            if (!reading_password)
            {
                if (name_index < 19)
                    name[name_index++] = ch;
            }
            else
            {
                // store password characters
                if (pass_index < 19)
                    password[pass_index++] = ch;
            }
        }
    }

    /* Handle last line if file does not end with newline */
    if (name_index > 0)
    {
        password[pass_index] = '\0';

        struct user *temp = realloc(users,
                                    (user_count + 1) * sizeof(struct user));
        if (temp != NULL)
        {
            users = temp;

            strncpy(users[user_count].name, name, 19);
            users[user_count].name[19] = '\0';

            strncpy(users[user_count].password, password, 19);
            users[user_count].password[19] = '\0';

            user_count++;
        }
    }

    close(fd);
}

/* Function to create socket, bind, listen and accept clients */
void connection(struct sockaddr_in *my_addr, struct sockaddr_in *client_addr)
{
    // create TCP socket
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0)
    {
        perror("socket");
        exit(1);
    }

    // configure server address
    my_addr->sin_family = AF_INET;
    my_addr->sin_port = htons(PORT);
    my_addr->sin_addr.s_addr = INADDR_ANY;

    // bind socket with address
    if (bind(sockfd, (struct sockaddr *)my_addr, sizeof(*my_addr)) < 0)
    {
        perror("bind");
        close(sockfd);
        exit(1);
    }

    // start listening for clients
    if (listen(sockfd, 10) < 0)
    {
        perror("listen");
        exit(1);
    }

    printf("Server started...\n");

    /* Accept clients continuously */
    while (1)
    {
        socklen_t len = sizeof(*client_addr);

        int *client_fd = malloc(sizeof(int));
        *client_fd = accept(sockfd, (struct sockaddr *)client_addr, &len);

        if (*client_fd < 0)
        {
            perror("accept");
            free(client_fd);
            continue;
        }

        // create thread for each client
        pthread_t tid;
        pthread_create(&tid, NULL, client_handler, client_fd);
        pthread_detach(tid);
    }
}

/* Thread function to handle each connected client */
void *client_handler(void *arg)
{
    int client_fd = *(int *)arg;
    free(arg);

    chat_packet packet;

    while (1)
    {
        memset(&packet, 0, sizeof(packet));

        int total = 0;

        // receive complete packet
        while (total < sizeof(chat_packet))
        {
            int n = recv(client_fd,
                         ((char *)&packet) + total,
                         sizeof(chat_packet) - total,
                         0);

            if (n <= 0)
            {
                printf("Client disconnected\n");

                // remove user from online list
                remove_user(client_fd);

                close(client_fd);
                return NULL;
            }

            total += n;
        }

        printf("Opcode received: %d\n", packet.opcode);

        // perform server operation based on opcode
        server_operation(&packet, client_fd);
    }
}

/* Decide which operation to perform */
void server_operation(chat_packet *packet, int client_fd)
{
    if (packet->opcode == SIGNUP)
    {
        signup(client_fd, packet);
    }
    else if (packet->opcode == LOGIN)
    {
        login(client_fd, packet);
    }
    else if (packet->opcode == GROUP_CHAT)
    {
        // broadcast message to all users
        send_to_all(packet->body.msg_packet.msg,
                    packet->user_info.name);
    }
    else if (packet->opcode == SINGLE_CHAT)
    {
        // send private message
        single_chat_server(packet, client_fd);
    }
    else if (packet->opcode == LOGOUT)
    {
        printf("Logout received\n");

        remove_user(client_fd);
        close(client_fd);

        pthread_exit(NULL);
    }
}

/* Handle signup request */
void signup(int client_fd, chat_packet *packet)
{
    chat_packet response;
    memset(&response, 0, sizeof(response));
    response.opcode = ACK;

    pthread_mutex_lock(&lock);

    // check if user already exists
    if (check_for_user(packet->user_info.name) == SUCCESS)
    {
        add_user(packet->user_info.name, packet->user_info.password);

        response.body.ack_packet.status = SUCCESS;
    }
    else
    {
        response.body.ack_packet.status = FAILURE;
    }

    pthread_mutex_unlock(&lock);

    send(client_fd, &response, sizeof(chat_packet), 0);
}

/* Check if username already exists in database */
int check_for_user(char *name)
{
    for (int i = 0; i < user_count; i++)
    {
        if (strcmp(users[i].name, name) == 0)
        {
            return FAILURE;
        }
    }

    return SUCCESS;
}

/* Login operation */
void login(int client_fd, chat_packet *packet)
{
    chat_packet response;
    memset(&response, 0, sizeof(response));
    response.opcode = ACK;

    // check username and password
    if (validate_credentials(packet->user_info.name,
                             packet->user_info.password) == FAILURE)
    {
        response.body.ack_packet.status = FAILURE;
        send(client_fd, &response, sizeof(chat_packet), 0);
        return;
    }

    pthread_mutex_lock(&online_lock);

    // check if already logged in
    if (is_user_online(packet->user_info.name))
    {
        pthread_mutex_unlock(&online_lock);

        response.body.ack_packet.status = FAILURE;
        send(client_fd, &response, sizeof(chat_packet), 0);
        return;
    }

    // add user to online list
    insert_at_first(&head, packet->user_info.name, client_fd);

    pthread_mutex_unlock(&online_lock);

    // send login success
    response.body.ack_packet.status = SUCCESS;
    send(client_fd, &response, sizeof(chat_packet), 0);

    // notify other users that new user is online
    pthread_mutex_lock(&online_lock);

    struct online_user *temp = head;

    while (temp != NULL)
    {
        if (temp->sockfd != client_fd)
        {
            chat_packet notify;
            memset(&notify, 0, sizeof(notify));

            notify.opcode = USER_ONLINE;
            strcpy(notify.user_info.name, packet->user_info.name);

            send(temp->sockfd, &notify, sizeof(chat_packet), 0);
        }

        temp = temp->next;
    }

    pthread_mutex_unlock(&online_lock);

    // send list of already online users
    pthread_mutex_lock(&online_lock);

    temp = head;
    while (temp != NULL)
    {
        if (strcmp(temp->username, packet->user_info.name) != 0)
        {
            chat_packet list_packet;
            memset(&list_packet, 0, sizeof(list_packet));

            list_packet.stop = 0;
            strcpy(list_packet.user_info.name, temp->username);

            send(client_fd, &list_packet, sizeof(chat_packet), 0);
        }

        temp = temp->next;
    }

    pthread_mutex_unlock(&online_lock);

    // indicate end of list
    chat_packet end_packet;
    memset(&end_packet, 0, sizeof(end_packet));
    end_packet.stop = 1;

    send(client_fd, &end_packet, sizeof(chat_packet), 0);
}